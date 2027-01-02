/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once
#include "textautogeneratetextmcpprotocolcore_export.h"
#include <QJsonObject>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolClientCapabilities>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolImplementation>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolUtils>
#include <optional>
class QDebug;
namespace TextAutoGenerateTextMcpProtocolCore
{
/*!
 * \class TextAutoGenerateTextMcpProtocolCore::McpProtocolRequestMeta
 * \brief The McpProtocolRequestMeta class
 * \author Laurent Montel <montel@kde.org>
 * \inmodule TextAutoGenerateTextMcpProtocolCore
 * \inheaderfile TextAutoGenerateTextMcpProtocolCore/McpProtocolRequestMeta
 *
 * "_meta" field of request params: progress token and other keys.
 */
class TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT McpProtocolRequestMeta
{
public:
    /*!
     */
    McpProtocolRequestMeta();

    /*!
     */
    [[nodiscard]] bool operator==(const McpProtocolRequestMeta &other) const;

    /*!
     */
    [[nodiscard]] static McpProtocolRequestMeta fromJson(const QJsonObject &obj);
    /*!
     */
    [[nodiscard]] static QJsonObject toJson(const McpProtocolRequestMeta &meta);

    /*!
     */
    [[nodiscard]] std::optional<McpProtocolUtils::ProgressToken> progressToken() const;
    /*!
     */
    void setProgressToken(std::optional<McpProtocolUtils::ProgressToken> newProgressToken);

    /*!
     * "io.modelcontextprotocol/protocolVersion": protocol version of this request (2026-07-28, required).
     */
    [[nodiscard]] std::optional<QString> protocolVersion() const;
    /*!
     */
    void setProtocolVersion(std::optional<QString> newProtocolVersion);

    /*!
     * "io.modelcontextprotocol/clientCapabilities": client capabilities for this request (2026-07-28, required).
     */
    [[nodiscard]] std::optional<McpProtocolClientCapabilities> clientCapabilities() const;
    /*!
     */
    void setClientCapabilities(std::optional<McpProtocolClientCapabilities> newClientCapabilities);

    /*!
     * "io.modelcontextprotocol/clientInfo": client identity (2026-07-28, recommended).
     */
    [[nodiscard]] std::optional<McpProtocolImplementation> clientInfo() const;
    /*!
     */
    void setClientInfo(std::optional<McpProtocolImplementation> newClientInfo);

    /*!
     * "io.modelcontextprotocol/logLevel": replaces logging/setLevel (2026-07-28).
     * When absent the server must not send notifications/message for this request.
     */
    [[nodiscard]] std::optional<McpProtocolUtils::LoggingLevel> logLevel() const;
    /*!
     */
    void setLogLevel(std::optional<McpProtocolUtils::LoggingLevel> newLogLevel);

    /*!
     * Other "_meta" keys (e.g. "io.modelcontextprotocol/related-task")
     */
    [[nodiscard]] QJsonObject additionalProperties() const;
    /*!
     */
    void setAdditionalProperties(QJsonObject newAdditionalProperties);

private:
    std::optional<McpProtocolUtils::ProgressToken> mProgressToken;
    std::optional<QString> mProtocolVersion;
    std::optional<McpProtocolClientCapabilities> mClientCapabilities;
    std::optional<McpProtocolImplementation> mClientInfo;
    std::optional<McpProtocolUtils::LoggingLevel> mLogLevel;
    QJsonObject mAdditionalProperties;
};
}
Q_DECLARE_TYPEINFO(TextAutoGenerateTextMcpProtocolCore::McpProtocolRequestMeta, Q_RELOCATABLE_TYPE);
TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolRequestMeta &t);
