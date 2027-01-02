/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "mcpprotocolresult.h"
#include <QDebug>
#include <QSet>

using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;
McpProtocolResult::McpProtocolResult() = default;

bool McpProtocolResult::operator==(const McpProtocolResult &other) const = default;

QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolResult &t)
{
    d.space() << "meta:" << t.meta();
    if (const auto type = t.resultType(); type.has_value()) {
        d.space() << "resultType:" << TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::convertResultTypeToString(*type);
    }
    d.space() << "additionalProperties:" << t.additionalProperties();
    return d;
}

McpProtocolResult McpProtocolResult::fromJson(const QJsonObject &obj)
{
    McpProtocolResult prompt;
    if (const QJsonValue metaValue = obj.value("_meta"_L1); metaValue.isObject()) {
        prompt.setMeta(McpProtocolMeta::fromJson(metaValue.toObject()));
    }
    QSet<QString> knownKeys{"_meta"_L1};
    if (const QJsonValue resultTypeValue = obj.value("resultType"_L1); resultTypeValue.isString()) {
        const McpProtocolUtils::ResultType type = McpProtocolUtils::convertResultTypeFromString(resultTypeValue.toString());
        // Keep unrecognized values in additionalProperties so they survive a round trip
        if (type != McpProtocolUtils::ResultType::Unknown) {
            prompt.setResultType(type);
            knownKeys.insert(u"resultType"_s);
        }
    }
    {
        QJsonObject additionalObjs;
        for (auto it = obj.constBegin(); it != obj.constEnd(); ++it) {
            if (!knownKeys.contains(it.key())) {
                additionalObjs.insert(it.key(), it.value());
            }
        }
        prompt.setAdditionalProperties(std::move(additionalObjs));
    }
    return prompt;
}

QJsonObject McpProtocolResult::toJson(const McpProtocolResult &result)
{
    QJsonObject obj;
    if (result.meta().has_value()) {
        obj["_meta"_L1] = McpProtocolMeta::toJson(*result.meta());
    }
    if (const auto type = result.resultType(); type.has_value() && *type != McpProtocolUtils::ResultType::Unknown) {
        obj["resultType"_L1] = McpProtocolUtils::convertResultTypeToString(*type);
    }
    const QJsonObject additionalProperties = result.additionalProperties();
    for (auto it = additionalProperties.constBegin(); it != additionalProperties.constEnd(); ++it) {
        obj.insert(it.key(), it.value());
    }
    return obj;
}

std::optional<McpProtocolMeta> McpProtocolResult::meta() const
{
    return mMeta;
}

void McpProtocolResult::setMeta(std::optional<McpProtocolMeta> newMeta)
{
    mMeta = std::move(newMeta);
}

std::optional<McpProtocolImplementation> McpProtocolResult::serverInfo() const
{
    if (!mMeta.has_value() || !mMeta->meta().has_value()) {
        return std::nullopt;
    }
    const QJsonValue value = mMeta->meta()->value(McpProtocolUtils::metaServerInfoKey);
    if (!value.isObject()) {
        return std::nullopt;
    }
    return McpProtocolImplementation::fromJson(value.toObject());
}

void McpProtocolResult::setServerInfo(const std::optional<McpProtocolImplementation> &newServerInfo)
{
    QMap<QString, QJsonValue> map;
    if (mMeta.has_value() && mMeta->meta().has_value()) {
        map = *mMeta->meta();
    }
    if (newServerInfo.has_value()) {
        map.insert(McpProtocolUtils::metaServerInfoKey, McpProtocolImplementation::toJson(*newServerInfo));
    } else {
        map.remove(McpProtocolUtils::metaServerInfoKey);
    }
    if (map.isEmpty()) {
        mMeta.reset();
        return;
    }
    McpProtocolMeta meta;
    meta.setMeta(std::move(map));
    mMeta = std::move(meta);
}

std::optional<McpProtocolUtils::ResultType> McpProtocolResult::resultType() const
{
    return mResultType;
}

void McpProtocolResult::setResultType(std::optional<McpProtocolUtils::ResultType> newResultType)
{
    mResultType = newResultType;
}

McpProtocolUtils::ResultType McpProtocolResult::effectiveResultType() const
{
    return mResultType.value_or(McpProtocolUtils::ResultType::Complete);
}

QJsonObject McpProtocolResult::additionalProperties() const
{
    return mAdditionalProperties;
}

void McpProtocolResult::setAdditionalProperties(QJsonObject newAdditionalProperties)
{
    mAdditionalProperties = std::move(newAdditionalProperties);
}
