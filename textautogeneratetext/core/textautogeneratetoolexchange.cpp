/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "textautogeneratetoolexchange.h"
#include "textautogeneratetextcore_memory_debug.h"
#include <QJsonDocument>
#include <QJsonObject>

using namespace TextAutoGenerateText;
using namespace Qt::Literals::StringLiterals;

namespace
{
// Only the beginning of the text is processed: tool results can be very big.
[[nodiscard]] QString preview(const QString &text)
{
    QString str = text.left(TextAutoGenerateToolExchange::previewMaxLength).simplified();
    if (text.size() > TextAutoGenerateToolExchange::previewMaxLength) {
        str += u'…';
    }
    return str;
}

[[nodiscard]] bool isToolResult(const QJsonObject &obj)
{
    return obj.value("role"_L1).toString() == "tool"_L1;
}

// Ollama doesn't generate id: result belongs to first call with same name without result
[[nodiscard]] bool resultMatchesCall(const QString &resultId, const QString &resultName, const QString &callId, const QString &callName)
{
    return resultId.isEmpty() ? callName == resultName : callId == resultId;
}
}

bool TextAutoGenerateToolExchange::ToolExchangeInfo::hasResult() const
{
    return resultSize >= 0;
}

bool TextAutoGenerateToolExchange::ToolExchangeInfo::operator==(const ToolExchangeInfo &other) const
{
    return id == other.id && name == other.name && arguments == other.arguments && resultPreview == other.resultPreview && resultSize == other.resultSize;
}

bool TextAutoGenerateToolExchange::ToolExchangeDetails::operator==(const ToolExchangeDetails &other) const
{
    return id == other.id && name == other.name && arguments == other.arguments && result == other.result && hasResult == other.hasResult;
}

TextAutoGenerateToolExchange::TextAutoGenerateToolExchange()
{
    qCDebug(TEXTAUTOGENERATETEXT_CORE_MEMORY_LOG) << " TextAutoGenerateToolExchange created " << this;
}

TextAutoGenerateToolExchange::~TextAutoGenerateToolExchange()
{
    qCDebug(TEXTAUTOGENERATETEXT_CORE_MEMORY_LOG) << " TextAutoGenerateToolExchange deleted " << this;
}

TextAutoGenerateToolExchange::TextAutoGenerateToolExchange(const TextAutoGenerateToolExchange &other)
    : QSharedData(other)
    , mToolExchange(other.mToolExchange)
    , mToolExchangeInfo(other.mToolExchangeInfo)
{
    qCDebug(TEXTAUTOGENERATETEXT_CORE_MEMORY_LOG) << " TextAutoGenerateToolExchange created " << this;
}

QJsonArray TextAutoGenerateToolExchange::toolExchange() const
{
    return mToolExchange;
}

void TextAutoGenerateToolExchange::setToolExchange(const QJsonArray &newToolExchange)
{
    mToolExchange = newToolExchange;
    mToolExchangeInfo.clear();
    for (const auto &value : newToolExchange) {
        updateInfo(value.toObject());
    }
}

void TextAutoGenerateToolExchange::appendToolExchange(const QString &content,
                                                      const QList<TextAutoGenerateText::TextAutoGenerateReply::ToolCallArgumentInfo> &toolCalls,
                                                      const QList<std::pair<QByteArray, QString>> &results)
{
    QJsonArray calls;
    for (const auto &toolCall : toolCalls) {
        calls.append(QJsonObject{
            {"id"_L1, QString::fromLatin1(toolCall.id)},
            {"name"_L1, QString::fromLatin1(toolCall.toolName)},
            {"arguments"_L1, toolCall.arguments},
        });
    }
    appendEntry(QJsonObject{{"role"_L1, u"assistant"_s}, {"content"_L1, content}, {"tool_calls"_L1, calls}});
    for (int i = 0; i < results.count(); ++i) {
        // Results are in same order as tool calls
        const QByteArray name = i < toolCalls.count() ? toolCalls.at(i).toolName : QByteArray();
        appendEntry(QJsonObject{
            {"role"_L1, u"tool"_s},
            {"tool_call_id"_L1, QString::fromLatin1(results.at(i).first)},
            {"name"_L1, QString::fromLatin1(name)},
            {"content"_L1, results.at(i).second},
        });
    }
}

void TextAutoGenerateToolExchange::appendEntry(const QJsonObject &obj)
{
    mToolExchange.append(obj);
    updateInfo(obj);
}

void TextAutoGenerateToolExchange::updateInfo(const QJsonObject &obj)
{
    if (isToolResult(obj)) {
        const QString id = obj.value("tool_call_id"_L1).toString();
        const QString name = obj.value("name"_L1).toString();
        for (auto &info : mToolExchangeInfo) {
            if (!info.hasResult() && resultMatchesCall(id, name, info.id, info.name)) {
                const QString content = obj.value("content"_L1).toString();
                info.resultPreview = preview(content);
                info.resultSize = content.size();
                return;
            }
        }
        return;
    }
    const QJsonArray calls = obj.value("tool_calls"_L1).toArray();
    for (const auto &value : calls) {
        const QJsonObject call = value.toObject();
        ToolExchangeInfo info;
        info.id = call.value("id"_L1).toString();
        info.name = call.value("name"_L1).toString();
        info.arguments = preview(QString::fromUtf8(QJsonDocument(call.value("arguments"_L1).toObject()).toJson(QJsonDocument::Compact)));
        mToolExchangeInfo.append(std::move(info));
    }
}

QList<TextAutoGenerateToolExchange::ToolExchangeInfo> TextAutoGenerateToolExchange::toolExchangeInfo() const
{
    return mToolExchangeInfo;
}

QList<TextAutoGenerateToolExchange::ToolExchangeDetails> TextAutoGenerateToolExchange::fullDetails() const
{
    QList<ToolExchangeDetails> detailsList;
    detailsList.reserve(mToolExchangeInfo.count());
    for (const auto &value : mToolExchange) {
        const QJsonObject obj = value.toObject();
        if (isToolResult(obj)) {
            const QString id = obj.value("tool_call_id"_L1).toString();
            const QString name = obj.value("name"_L1).toString();
            for (auto &details : detailsList) {
                if (!details.hasResult && resultMatchesCall(id, name, details.id, details.name)) {
                    details.result = obj.value("content"_L1).toString();
                    details.hasResult = true;
                    break;
                }
            }
            continue;
        }
        const QJsonArray calls = obj.value("tool_calls"_L1).toArray();
        for (const auto &callValue : calls) {
            const QJsonObject call = callValue.toObject();
            ToolExchangeDetails details;
            details.id = call.value("id"_L1).toString();
            details.name = call.value("name"_L1).toString();
            details.arguments = QString::fromUtf8(QJsonDocument(call.value("arguments"_L1).toObject()).toJson(QJsonDocument::Indented)).trimmed();
            detailsList.append(std::move(details));
        }
    }
    return detailsList;
}

bool TextAutoGenerateToolExchange::isEmpty() const
{
    return mToolExchange.isEmpty();
}

bool TextAutoGenerateToolExchange::operator==(const TextAutoGenerateToolExchange &other) const
{
    return mToolExchange == other.mToolExchange;
}

QDebug operator<<(QDebug d, const TextAutoGenerateText::TextAutoGenerateToolExchange::ToolExchangeInfo &t)
{
    d.space() << "id:" << t.id;
    d.space() << "name:" << t.name;
    d.space() << "arguments:" << t.arguments;
    d.space() << "resultPreview:" << t.resultPreview;
    d.space() << "resultSize:" << t.resultSize;
    return d;
}

QDebug operator<<(QDebug d, const TextAutoGenerateText::TextAutoGenerateToolExchange::ToolExchangeDetails &t)
{
    d.space() << "id:" << t.id;
    d.space() << "name:" << t.name;
    d.space() << "arguments:" << t.arguments;
    d.space() << "result:" << t.result;
    d.space() << "hasResult:" << t.hasResult;
    return d;
}

QDebug operator<<(QDebug d, const TextAutoGenerateText::TextAutoGenerateToolExchange &t)
{
    d.space() << "toolExchangeInfo:" << t.toolExchangeInfo();
    return d;
}
