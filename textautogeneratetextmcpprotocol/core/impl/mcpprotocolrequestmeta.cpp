/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "mcpprotocolrequestmeta.h"
#include "textautogeneratetextmcpprotocol_core_debug.h"
#include <QDebug>

using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;
McpProtocolRequestMeta::McpProtocolRequestMeta() = default;

bool McpProtocolRequestMeta::operator==(const McpProtocolRequestMeta &other) const = default;

QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolRequestMeta &t)
{
    d.space() << "progressToken:" << t.progressToken();
    d.space() << "protocolVersion:" << t.protocolVersion();
    if (const auto capabilities = t.clientCapabilities(); capabilities.has_value()) {
        d.space() << "clientCapabilities:" << *capabilities;
    }
    if (const auto clientInfo = t.clientInfo(); clientInfo.has_value()) {
        d.space() << "clientInfo:" << *clientInfo;
    }
    if (const auto logLevel = t.logLevel(); logLevel.has_value()) {
        d.space() << "logLevel:" << McpProtocolUtils::convertLoggingLevelToString(*logLevel);
    }
    d.space() << "additionalProperties:" << t.additionalProperties();
    return d;
}

McpProtocolRequestMeta McpProtocolRequestMeta::fromJson(const QJsonObject &obj)
{
    McpProtocolRequestMeta meta;
    QJsonObject additionalProperties = obj;
    if (const QJsonValue progressTokenValue = obj.value("progressToken"_L1); progressTokenValue.isString() || progressTokenValue.isDouble()) {
        meta.setProgressToken(McpProtocolUtils::progressTokenFromJson(progressTokenValue));
        additionalProperties.remove("progressToken"_L1);
    } else if (!progressTokenValue.isUndefined()) {
        // Keep invalid value as is: it's saved again by toJson()
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolRequestMeta: invalid field 'progressToken'" << progressTokenValue;
    }
    // Invalid values are kept in additionalProperties: they're saved again by toJson()
    if (const QJsonValue value = obj.value(McpProtocolUtils::metaProtocolVersionKey); value.isString()) {
        meta.setProtocolVersion(value.toString());
        additionalProperties.remove(McpProtocolUtils::metaProtocolVersionKey);
    } else if (!value.isUndefined()) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolRequestMeta: invalid field" << McpProtocolUtils::metaProtocolVersionKey << value;
    }
    if (const QJsonValue value = obj.value(McpProtocolUtils::metaClientCapabilitiesKey); value.isObject()) {
        meta.setClientCapabilities(McpProtocolClientCapabilities::fromJson(value.toObject()));
        additionalProperties.remove(McpProtocolUtils::metaClientCapabilitiesKey);
    } else if (!value.isUndefined()) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolRequestMeta: invalid field" << McpProtocolUtils::metaClientCapabilitiesKey << value;
    }
    if (const QJsonValue value = obj.value(McpProtocolUtils::metaClientInfoKey); value.isObject()) {
        meta.setClientInfo(McpProtocolImplementation::fromJson(value.toObject()));
        additionalProperties.remove(McpProtocolUtils::metaClientInfoKey);
    } else if (!value.isUndefined()) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolRequestMeta: invalid field" << McpProtocolUtils::metaClientInfoKey << value;
    }
    if (const QJsonValue value = obj.value(McpProtocolUtils::metaLogLevelKey); value.isString()) {
        if (const McpProtocolUtils::LoggingLevel level = McpProtocolUtils::convertLoggingLevelFromString(value.toString());
            level != McpProtocolUtils::LoggingLevel::Unknown) {
            meta.setLogLevel(level);
            additionalProperties.remove(McpProtocolUtils::metaLogLevelKey);
        }
    } else if (!value.isUndefined()) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolRequestMeta: invalid field" << McpProtocolUtils::metaLogLevelKey << value;
    }
    meta.setAdditionalProperties(std::move(additionalProperties));
    return meta;
}

QJsonObject McpProtocolRequestMeta::toJson(const McpProtocolRequestMeta &meta)
{
    QJsonObject obj = meta.additionalProperties();
    if (meta.progressToken().has_value()) {
        obj["progressToken"_L1] = McpProtocolUtils::progressTokenToJson(*meta.progressToken());
    }
    if (const auto protocolVersion = meta.protocolVersion(); protocolVersion.has_value()) {
        obj[McpProtocolUtils::metaProtocolVersionKey] = *protocolVersion;
    }
    if (const auto capabilities = meta.clientCapabilities(); capabilities.has_value()) {
        obj[McpProtocolUtils::metaClientCapabilitiesKey] = McpProtocolClientCapabilities::toJson(*capabilities);
    }
    if (const auto clientInfo = meta.clientInfo(); clientInfo.has_value()) {
        obj[McpProtocolUtils::metaClientInfoKey] = McpProtocolImplementation::toJson(*clientInfo);
    }
    if (const auto logLevel = meta.logLevel(); logLevel.has_value() && *logLevel != McpProtocolUtils::LoggingLevel::Unknown) {
        obj[McpProtocolUtils::metaLogLevelKey] = McpProtocolUtils::convertLoggingLevelToString(*logLevel);
    }
    return obj;
}

std::optional<McpProtocolUtils::ProgressToken> McpProtocolRequestMeta::progressToken() const
{
    return mProgressToken;
}

void McpProtocolRequestMeta::setProgressToken(std::optional<McpProtocolUtils::ProgressToken> newProgressToken)
{
    mProgressToken = std::move(newProgressToken);
}

std::optional<QString> McpProtocolRequestMeta::protocolVersion() const
{
    return mProtocolVersion;
}

void McpProtocolRequestMeta::setProtocolVersion(std::optional<QString> newProtocolVersion)
{
    mProtocolVersion = std::move(newProtocolVersion);
}

std::optional<McpProtocolClientCapabilities> McpProtocolRequestMeta::clientCapabilities() const
{
    return mClientCapabilities;
}

void McpProtocolRequestMeta::setClientCapabilities(std::optional<McpProtocolClientCapabilities> newClientCapabilities)
{
    mClientCapabilities = std::move(newClientCapabilities);
}

std::optional<McpProtocolImplementation> McpProtocolRequestMeta::clientInfo() const
{
    return mClientInfo;
}

void McpProtocolRequestMeta::setClientInfo(std::optional<McpProtocolImplementation> newClientInfo)
{
    mClientInfo = std::move(newClientInfo);
}

std::optional<McpProtocolUtils::LoggingLevel> McpProtocolRequestMeta::logLevel() const
{
    return mLogLevel;
}

void McpProtocolRequestMeta::setLogLevel(std::optional<McpProtocolUtils::LoggingLevel> newLogLevel)
{
    mLogLevel = newLogLevel;
}

QJsonObject McpProtocolRequestMeta::additionalProperties() const
{
    return mAdditionalProperties;
}

void McpProtocolRequestMeta::setAdditionalProperties(QJsonObject newAdditionalProperties)
{
    mAdditionalProperties = std::move(newAdditionalProperties);
}
