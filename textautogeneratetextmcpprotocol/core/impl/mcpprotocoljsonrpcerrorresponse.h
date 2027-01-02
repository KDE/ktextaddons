/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once
#include "textautogeneratetextmcpprotocolcore_export.h"
#include <QString>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolError>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolUtils>
#include <optional>
class QJsonObject;
class QDebug;
namespace TextAutoGenerateTextMcpProtocolCore
{
/*!
 * \class TextAutoGenerateTextMcpProtocolCore::McpProtocolJSONRPCErrorResponse
 * \inmodule TextAutoGenerateTextMcpProtocolCore
 * \inheaderfile TextAutoGenerateTextMcpProtocolCore/McpProtocolJSONRPCErrorResponse
 */
class TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT McpProtocolJSONRPCErrorResponse
{
public:
    /*!
     */
    McpProtocolJSONRPCErrorResponse();

    /*!
     */
    [[nodiscard]] bool operator==(const McpProtocolJSONRPCErrorResponse &other) const;

    /*!
     */
    [[nodiscard]] static McpProtocolJSONRPCErrorResponse fromJson(const QJsonObject &obj);
    /*!
     */
    [[nodiscard]] static QJsonObject toJson(const McpProtocolJSONRPCErrorResponse &response);

    /*!
     */
    [[nodiscard]] McpProtocolError error() const;
    /*!
     */
    void setError(McpProtocolError newError);

    /*!
     */
    [[nodiscard]] std::optional<McpProtocolUtils::RequestId> id() const;
    /*!
     */
    void setId(std::optional<McpProtocolUtils::RequestId> newId);

private:
    McpProtocolError mError;
    std::optional<McpProtocolUtils::RequestId> mId;
};
}
Q_DECLARE_TYPEINFO(TextAutoGenerateTextMcpProtocolCore::McpProtocolJSONRPCErrorResponse, Q_RELOCATABLE_TYPE);
TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolJSONRPCErrorResponse &t);
