/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once
#include "textautogeneratetextmcpprotocolcore_export.h"
#include <QJsonObject>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolImplementation>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolMeta>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolUtils>
#include <optional>

class QDebug;
namespace TextAutoGenerateTextMcpProtocolCore
{
/*!
 * \class TextAutoGenerateTextMcpProtocolCore::McpProtocolResult
 * \inmodule TextAutoGenerateTextMcpProtocolCore
 * \inheaderfile TextAutoGenerateTextMcpProtocolCore/McpProtocolResult
 */
class TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT McpProtocolResult
{
public:
    /*!
     */
    McpProtocolResult();

    /*!
     */
    [[nodiscard]] bool operator==(const McpProtocolResult &other) const;

    /*!
     */
    [[nodiscard]] static McpProtocolResult fromJson(const QJsonObject &obj);
    /*!
     */
    [[nodiscard]] static QJsonObject toJson(const McpProtocolResult &result);

    /*!
     */
    [[nodiscard]] std::optional<McpProtocolMeta> meta() const;
    /*!
     */
    void setMeta(std::optional<McpProtocolMeta> newMeta);

    /*!
     * "io.modelcontextprotocol/serverInfo" key of "_meta" (2026-07-28, recommended).
     * Empty when absent or invalid.
     */
    [[nodiscard]] std::optional<McpProtocolImplementation> serverInfo() const;
    /*!
     * Stores \a newServerInfo in "_meta" (removes the key when empty). Other "_meta" keys are kept.
     */
    void setServerInfo(const std::optional<McpProtocolImplementation> &newServerInfo);

    /*!
     * Raw "resultType" field (protocol 2026-07-28). Empty when the field is absent
     * or has an unrecognized value (which is then kept in additionalProperties()).
     */
    [[nodiscard]] std::optional<McpProtocolUtils::ResultType> resultType() const;
    /*!
     */
    void setResultType(std::optional<McpProtocolUtils::ResultType> newResultType);

    /*!
     * Result type to act on: results from servers older than 2026-07-28 have no
     * "resultType" field and must be treated as complete.
     */
    [[nodiscard]] McpProtocolUtils::ResultType effectiveResultType() const;

    /*!
     */
    [[nodiscard]] QJsonObject additionalProperties() const;
    /*!
     */
    void setAdditionalProperties(QJsonObject newAdditionalProperties);

private:
    std::optional<McpProtocolMeta> mMeta;
    std::optional<McpProtocolUtils::ResultType> mResultType;
    QJsonObject mAdditionalProperties;
};
}
Q_DECLARE_TYPEINFO(TextAutoGenerateTextMcpProtocolCore::McpProtocolResult, Q_RELOCATABLE_TYPE);
TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolResult &t);
