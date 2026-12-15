/*
  SPDX-FileCopyrightText: 2025-2026 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "textautogeneratemessage.h"
#include "textautogenerateanswerinfo.h"
#include "textautogeneratemessageutils.h"

#include <QCborValue>
#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateText;
bool TextAutoGenerateMessage::sAllowInsertText = false;

namespace
{
// Image attachments are stored as data URLs ("data:image/png;base64,<payload>"),
// see TextAutoGenerateAttachmentUtils::createAttachmentElementInfoFromFile().
// Ollama expects only the base64 payload.
[[nodiscard]] QByteArray imageBase64Payload(const QByteArray &content)
{
    if (content.startsWith("data:"_ba)) {
        if (const qsizetype commaIdx = content.indexOf(','); commaIdx != -1) {
            return content.sliced(commaIdx + 1);
        }
    }
    return content;
}

[[nodiscard]] QJsonArray ollamaImages(const TextAutoGenerateAttachments *attachments)
{
    QJsonArray images;
    if (!attachments) {
        return images;
    }
    const auto atts = attachments->messageAttachments();
    for (const auto &att : atts) {
        if (att.attachmentType() == TextAutoGenerateAttachment::AttachmentType::Image) {
            images.append(QString::fromLatin1(imageBase64Payload(att.content())));
        }
    }
    return images;
}
}

TextAutoGenerateMessage::TextAutoGenerateMessage() = default;

TextAutoGenerateMessage::~TextAutoGenerateMessage() = default;

QDebug operator<<(QDebug d, const TextAutoGenerateText::TextAutoGenerateMessage &t)
{
    d.space() << "content:" << t.content();
    d.space() << "htmlGenerated:" << t.htmlGenerated();
    d.space() << "sender:" << t.sender();
    d.space() << "dateTime:" << t.dateTime();
    d.space() << "in progress:" << t.inProgress();
    d.space() << "uuid:" << t.uuid();
    d.space() << "answerUuid:" << t.answerUuid();
    d.space() << "mouseHover:" << t.mouseHover();
    d.space() << "editingMode:" << t.editingMode();
    d.space() << "toolStatus:" << t.toolStatus();
    d.space() << "toolExchangeExpanded:" << t.toolExchangeExpanded();
    if (t.messageInfo()) {
        d.space() << "message Info:" << *t.messageInfo();
    }
    if (t.messageAttachments()) {
        d.space() << "Message Attachments:" << *t.messageAttachments();
    }

    return d;
}

QString TextAutoGenerateMessage::content() const
{
    return mContent;
}

void TextAutoGenerateMessage::generateHtml(const QString &searchText, int hightLightStringIndex)
{
    int numberOfTextSearchFound = 0;
    mHtmlGenerated =
        TextAutoGenerateMessageUtils::convertTextToHtml(mContent, mUuid, searchText, numberOfTextSearchFound, hightLightStringIndex, sAllowInsertText);
    mNumberOfTextSearched = numberOfTextSearchFound;
}

void TextAutoGenerateMessage::setContent(const QString &newContent)
{
    mContent = newContent;
}

TextAutoGenerateMessage::Sender TextAutoGenerateMessage::sender() const
{
    return mSender;
}

void TextAutoGenerateMessage::setSender(TextAutoGenerateMessage::Sender newSender)
{
    mSender = newSender;
}

qint64 TextAutoGenerateMessage::dateTime() const
{
    return mDateTime;
}

void TextAutoGenerateMessage::setDateTime(qint64 newDateTime)
{
    mDateTime = newDateTime;
    const QLocale locale;
    mDateTimeStr = locale.toString(QDateTime::fromSecsSinceEpoch(mDateTime));
}

bool TextAutoGenerateMessage::isValid() const
{
    return mSender != TextAutoGenerateMessage::Sender::Unknown;
}

bool TextAutoGenerateMessage::inProgress() const
{
    return messageStateValue(MessageState::InProgress);
}

void TextAutoGenerateMessage::setInProgress(bool newInProgress)
{
    assignMessageStateValue(MessageState::InProgress, newInProgress);
}

bool TextAutoGenerateMessage::operator==(const TextAutoGenerateMessage &other) const
{
    bool result = other.mUuid == mUuid && other.inProgress() == inProgress() && other.mSender == mSender && other.mDateTime == mDateTime
        && other.mContent == mContent && other.mAnswerUuid == mAnswerUuid && other.editingMode() == editingMode() && other.mToolExchange == mToolExchange;
    if (!result) {
        return false;
    }
    if (mInfo != other.mInfo) {
        return false;
    }
    if (messageInfo() && other.messageInfo()) {
        if (*messageInfo() == (*other.messageInfo())) {
            result = true;
        } else {
            return false;
        }
    } else if (!messageInfo() && !other.messageInfo()) {
        result = true;
    } else {
        return false;
    }
    if (messageAttachments() && other.messageAttachments()) {
        if (*messageAttachments() == (*other.messageAttachments())) {
            result = true;
        } else {
            return false;
        }
    } else if (!messageAttachments() && !other.messageAttachments()) {
        result = true;
    } else {
        return false;
    }

    return result;
}

QByteArray TextAutoGenerateMessage::uuid() const
{
    return mUuid;
}

void TextAutoGenerateMessage::setUuid(const QByteArray &newUuid)
{
    mUuid = newUuid;
}

QString TextAutoGenerateMessage::htmlGenerated() const
{
    return mHtmlGenerated;
}

QByteArray TextAutoGenerateMessage::answerUuid() const
{
    return mAnswerUuid;
}

void TextAutoGenerateMessage::setAnswerUuid(const QByteArray &newAnswerUuid)
{
    mAnswerUuid = newAnswerUuid;
}

QString TextAutoGenerateMessage::dateTimeStr() const
{
    return mDateTimeStr;
}

bool TextAutoGenerateMessage::mouseHover() const
{
    return messageStateValue(MessageState::HoverHighlight);
}

void TextAutoGenerateMessage::setMouseHover(bool newMouseHover)
{
    assignMessageStateValue(MessageState::HoverHighlight, newMouseHover);
}

bool TextAutoGenerateMessage::editingMode() const
{
    return messageStateValue(MessageState::Edited);
}

void TextAutoGenerateMessage::setEditingMode(bool newEditingMode)
{
    assignMessageStateValue(MessageState::Edited, newEditingMode);
}

bool TextAutoGenerateMessage::textToSpeechInProgress() const
{
    return messageStateValue(MessageState::TextToSpeechInProgress);
}

void TextAutoGenerateMessage::setTextToSpeechInProgress(bool newTextToSpeechInProgress)
{
    assignMessageStateValue(MessageState::TextToSpeechInProgress, newTextToSpeechInProgress);
}

QString TextAutoGenerateMessage::modelName() const
{
    if (mMessageInfo) {
        return mMessageInfo->modelName();
    }
    return {};
}

const TextAutoGenerateAnswerInfo *TextAutoGenerateMessage::messageInfo() const
{
    if (mMessageInfo) {
        return mMessageInfo.data();
    }
    return nullptr;
}

QList<QByteArray> TextAutoGenerateMessage::tools() const
{
    if (mMessageInfo) {
        return mMessageInfo->tools();
    }
    return {};
}

QString TextAutoGenerateMessage::instanceName() const
{
    if (mMessageInfo) {
        return mMessageInfo->instanceName();
    }
    return {};
}

QString TextAutoGenerateMessage::engineName() const
{
    if (mMessageInfo) {
        return mMessageInfo->engineName();
    }
    return {};
}

void TextAutoGenerateMessage::setMessageInfo(const TextAutoGenerateAnswerInfo &messageInfo)
{
    mMessageInfo = new TextAutoGenerateAnswerInfo(messageInfo);
}

QString TextAutoGenerateMessage::senderToString() const
{
    switch (mSender) {
    case Sender::Unknown:
        return {};
    case Sender::User:
        return u"user"_s;
    case Sender::Assistant:
        return u"llm"_s;
    case Sender::System:
        return u"system"_s;
    case Sender::Tool:
        return u"tool"_s;
    }
    Q_UNREACHABLE();
}

TextAutoGenerateMessage::Sender TextAutoGenerateMessage::senderFromString(const QString &str)
{
    if (str == "user"_L1) {
        return TextAutoGenerateMessage::Sender::User;
    } else if (str == "llm"_L1) {
        return TextAutoGenerateMessage::Sender::Assistant;
    } else if (str == "system"_L1) {
        return TextAutoGenerateMessage::Sender::System;
    } else if (str == "tool"_L1) {
        return TextAutoGenerateMessage::Sender::Tool;
    } else {
        return TextAutoGenerateMessage::Sender::Unknown;
    }
}

QJsonObject TextAutoGenerateMessage::serializeToJson(const TextAutoGenerateMessage &msg)
{
    QJsonObject o;
    o["identifier"_L1] = QString::fromLatin1(msg.mUuid);
    if (!msg.mAnswerUuid.isEmpty()) {
        o["answerIdentifier"_L1] = QString::fromLatin1(msg.mAnswerUuid);
    }
    o["text"_L1] = msg.mContent;
    if (msg.sender() != Sender::User) {
        if (auto info = msg.messageInfo(); info) {
            TextAutoGenerateAnswerInfo::serialize(*info, o);
        }
    }
    if (auto att = msg.messageAttachments(); att) {
        if (const QJsonArray array = TextAutoGenerateAttachments::serialize(*att); !array.isEmpty()) {
            o["attachments"_L1] = array;
        }
    }
    o["sender"_L1] = msg.senderToString();
    o["dateTime"_L1] = msg.mDateTime;
    if (const auto msgInfo = msg.info(); msgInfo.isValid()) {
        o["replyInfo"_L1] = TextAutoGenerateText::TextAutoGenerateTextReplyInfo::serialize(msgInfo);
    }
    if (!msg.mToolExchange.isEmpty()) {
        o["toolExchange"_L1] = msg.mToolExchange;
        o["toolExchangeExpanded"_L1] = msg.toolExchangeExpanded();
    }
    return o;
}

QByteArray TextAutoGenerateMessage::serialize(const TextAutoGenerateMessage &msg, bool toBinary)
{
    const QJsonObject o = serializeToJson(msg);
    if (toBinary) {
        return QCborValue::fromJsonValue(o).toCbor();
    }
    QJsonDocument d;
    d.setObject(o);
    return d.toJson(QJsonDocument::Indented);
}

TextAutoGenerateMessage TextAutoGenerateMessage::deserialize(const QJsonObject &o)
{
    TextAutoGenerateMessage msg;

    msg.setUuid(o["identifier"_L1].toString().toLatin1());
    msg.setAnswerUuid(o["answerIdentifier"_L1].toString().toLatin1());
    msg.setContent(o["text"_L1].toString());
    msg.generateHtml();

    const TextAutoGenerateAnswerInfo *const messageInfoDeserialized = TextAutoGenerateAnswerInfo::deserialize(o);
    if (messageInfoDeserialized->isValid()) {
        msg.setMessageInfo(*messageInfoDeserialized);
    }
    delete messageInfoDeserialized;

    // TODO fix argument
    const TextAutoGenerateAttachments *const attDeserialized = TextAutoGenerateAttachments::deserialize(o["attachments"_L1].toArray(), {});
    if (!attDeserialized->isEmpty()) {
        msg.setMessageAttachments(*attDeserialized);
    }
    delete attDeserialized;
    msg.setDateTime(o["dateTime"_L1].toInteger());
    msg.setSender(senderFromString(o["sender"_L1].toString()));

    msg.setInfo(TextAutoGenerateText::TextAutoGenerateTextReplyInfo::deserialize(o["replyInfo"_L1].toObject()));
    msg.setToolExchange(o["toolExchange"_L1].toArray());
    msg.setToolExchangeExpanded(o["toolExchangeExpanded"_L1].toBool(false));
    return msg;
}

QJsonObject TextAutoGenerateMessage::convertToOllamaChatJson(bool hasSystemMessageSupport, [[maybe_unused]] bool hasTextOnlySupport) const
{
    QJsonObject obj;
    if (mContent.isEmpty() && (!mMessageAttachments || mMessageAttachments->isEmpty())) {
        return obj;
    }
    QString role;
    switch (mSender) {
    case Sender::Unknown:
        break;
    case Sender::User:
        role = u"user"_s;
        break;
    case Sender::Assistant:
        role = u"assistant"_s;
        break;
    case Sender::System:
        if (hasSystemMessageSupport) {
            role = u"system"_s;
        } else {
            role = u"user"_s;
        }
        break;
    case Sender::Tool:
        role = u"tool"_s;
        break;
    }
    if (role.isEmpty()) {
        return obj;
    }
    obj["role"_L1] = role;
    QString contentStr = mContent;
    if (mMessageAttachments && !mMessageAttachments->isEmpty()) {
        const auto attachments = mMessageAttachments->messageAttachments();
        for (const auto &att : attachments) {
            if (att.attachmentType() == TextAutoGenerateText::TextAutoGenerateAttachment::AttachmentType::File) {
                contentStr += QString::fromUtf8(att.content());
            }
        }
    }
    obj["content"_L1] = contentStr;
    // Images are added in convertToChatJson(), as their format depends on the backend
    return obj;
}

QJsonArray TextAutoGenerateMessage::toolExchange() const
{
    return mToolExchange;
}

void TextAutoGenerateMessage::setToolExchange(const QJsonArray &newToolExchange)
{
    mToolExchange = newToolExchange;
}

QString TextAutoGenerateMessage::generateToolExchangeHtml() const
{
    if (mToolExchange.isEmpty()) {
        return {};
    }
    QStringList toolNames;
    toolNames.reserve(mToolExchange.count());
    for (const auto &value : mToolExchange) {
        const QJsonObject obj = value.toObject();
        if (obj["role"_L1].toString() == "tool"_L1) {
            toolNames.append(obj["name"_L1].toString());
        }
    }
    // TODO
    return toolNames.join(u", "_s);
}

void TextAutoGenerateMessage::appendToolExchange(const QString &content,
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
    mToolExchange.append(QJsonObject{{"role"_L1, u"assistant"_s}, {"content"_L1, content}, {"tool_calls"_L1, calls}});
    for (int i = 0; i < results.count(); ++i) {
        // Results are in same order as tool calls
        const QByteArray name = i < toolCalls.count() ? toolCalls.at(i).toolName : QByteArray();
        mToolExchange.append(QJsonObject{
            {"role"_L1, u"tool"_s},
            {"tool_call_id"_L1, QString::fromLatin1(results.at(i).first)},
            {"name"_L1, QString::fromLatin1(name)},
            {"content"_L1, results.at(i).second},
        });
    }
}

QJsonObject TextAutoGenerateMessage::convertToolExchangeToChatJson(const QJsonObject &obj, ToolCallFormat format)
{
    const QString role = obj.value("role"_L1).toString();
    if (role == "tool"_L1) {
        QJsonObject tool{{"role"_L1, role}, {"content"_L1, obj.value("content"_L1)}};
        switch (format) {
        case ToolCallFormat::OpenAI:
            tool["tool_call_id"_L1] = obj.value("tool_call_id"_L1);
            break;
        case ToolCallFormat::Ollama:
            tool["tool_name"_L1] = obj.value("name"_L1);
            break;
        }
        return tool;
    }
    QJsonArray toolCalls;
    const QJsonArray calls = obj.value("tool_calls"_L1).toArray();
    for (const auto &value : calls) {
        const QJsonObject call = value.toObject();
        switch (format) {
        case ToolCallFormat::OpenAI: {
            // OpenAI uses a json string for arguments
            const QJsonObject function{
                {"name"_L1, call.value("name"_L1)},
                {"arguments"_L1, QString::fromUtf8(QJsonDocument(call.value("arguments"_L1).toObject()).toJson(QJsonDocument::Compact))},
            };
            toolCalls.append(QJsonObject{{"id"_L1, call.value("id"_L1)}, {"type"_L1, u"function"_s}, {"function"_L1, function}});
            break;
        }
        case ToolCallFormat::Ollama: {
            const QJsonObject function{{"name"_L1, call.value("name"_L1)}, {"arguments"_L1, call.value("arguments"_L1)}};
            toolCalls.append(QJsonObject{{"function"_L1, function}});
            break;
        }
        }
    }
    return QJsonObject{{"role"_L1, u"assistant"_s}, {"content"_L1, obj.value("content"_L1)}, {"tool_calls"_L1, toolCalls}};
}

QList<QJsonObject> TextAutoGenerateMessage::convertToChatJson(bool hasSystemMessageSupport, bool hasTextOnlySupport, ToolCallFormat format) const
{
    QList<QJsonObject> list;
    for (const auto &value : mToolExchange) {
        list.append(convertToolExchangeToChatJson(value.toObject(), format));
    }
    if (QJsonObject obj = convertToOllamaChatJson(hasSystemMessageSupport, hasTextOnlySupport); !obj.isEmpty()) {
        // "images" only exists in Ollama native API; OpenAI-compatible APIs (MistralAI, ...) don't support it
        if (!hasTextOnlySupport && format == ToolCallFormat::Ollama) {
            if (const QJsonArray images = ollamaImages(messageAttachments()); !images.isEmpty()) {
                obj["images"_L1] = images;
            }
        }
        list.append(obj);
    }
    return list;
}

bool TextAutoGenerateMessage::messageStateValue(MessageState type) const
{
    return mMessageStates & type;
}

bool TextAutoGenerateMessage::toolExchangeExpanded() const
{
    return messageStateValue(MessageState::ToolExchangeExpanded);
}

void TextAutoGenerateMessage::setToolExchangeExpanded(bool newToolExchangeExpanded)
{
    assignMessageStateValue(MessageState::ToolExchangeExpanded, newToolExchangeExpanded);
}

TextAutoGenerateTextReplyInfo TextAutoGenerateMessage::info() const
{
    return mInfo;
}

void TextAutoGenerateMessage::setInfo(const TextAutoGenerateText::TextAutoGenerateTextReplyInfo &newInfo)
{
    mInfo = newInfo;
}

void TextAutoGenerateMessage::setToolStatus(const QString &info)
{
    mToolStatus = info;
}

QString TextAutoGenerateMessage::toolStatus() const
{
    return mToolStatus;
}

bool TextAutoGenerateMessage::allowInsertText()
{
    return sAllowInsertText;
}

void TextAutoGenerateMessage::setAllowInsertText(bool newSAllowInsertText)
{
    sAllowInsertText = newSAllowInsertText;
}

int TextAutoGenerateMessage::numberOfTextSearched() const
{
    return mNumberOfTextSearched;
}

const TextAutoGenerateAttachments *TextAutoGenerateMessage::messageAttachments() const
{
    if (mMessageAttachments) {
        return mMessageAttachments.data();
    }
    return nullptr;
}

void TextAutoGenerateMessage::setMessageAttachments(const TextAutoGenerateAttachments &newMessageAttachment)
{
    mMessageAttachments = new TextAutoGenerateAttachments(newMessageAttachment);
}

void TextAutoGenerateMessage::assignMessageStateValue(MessageState type, bool status)
{
    if (status) {
        mMessageStates |= type;
    } else {
        mMessageStates &= ~type;
    }
}
#include "moc_textautogeneratemessage.cpp"
