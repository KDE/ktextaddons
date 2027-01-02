/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once
#include "textautogeneratetextmcpprotocolcore_export.h"
#include <QByteArray>
#include <QLatin1StringView>
#include <QString>
#include <optional>
class QJsonObject;
namespace TextAutoGenerateTextMcpProtocolCore
{
/*!
 * \namespace TextAutoGenerateTextMcpProtocolCore::McpProtocolHttpUtils
 * \brief Helpers shared by client and server Streamable HTTP transports.
 *
 * Protocol 2026-07-28 is stateless over HTTP: no session, no GET stream, no stream resumption,
 * and each POST carries "MCP-Protocol-Version", "Mcp-Method" and, for some methods, "Mcp-Name" headers.
 */
namespace McpProtocolHttpUtils
{
inline constexpr QLatin1StringView protocolVersionHeader{"MCP-Protocol-Version"};
inline constexpr QLatin1StringView methodHeader{"Mcp-Method"};
inline constexpr QLatin1StringView nameHeader{"Mcp-Name"};
/*!
 * JSON-RPC error code sent when an Mcp-* header doesn't match the body (protocol 2026-07-28).
 */
inline constexpr int headerMismatchErrorCode = -32020;

/*!
 * Returns protocol version stored in "params._meta" of \a message, empty when there is none.
 * Stateless requests (protocol 2026-07-28) carry their version in each message.
 */
[[nodiscard]] TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QString messageProtocolVersion(const QJsonObject &message);

/*!
 * Returns true when HTTP transport of \a version is stateless (protocol 2026-07-28 and later).
 */
[[nodiscard]] TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT bool isStatelessProtocolVersion(const QString &version);

/*!
 * Returns true when "Mcp-Name" header is required for \a method.
 */
[[nodiscard]] TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT bool requiresNameHeader(const QString &method);

/*!
 * Returns the value of "Mcp-Name" header for \a message: tool or prompt name, resource uri or task id.
 * Empty when method doesn't use this header.
 */
[[nodiscard]] TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QString nameHeaderValue(const QJsonObject &message);

/*!
 * Encode \a value for a Mcp-* header: values which aren't plain printable ASCII, or which look like
 * an encoded value, are sent as "=?base64?<base64 of UTF-8>?=".
 */
[[nodiscard]] TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QByteArray encodeHeaderValue(const QString &value);

/*!
 * Decode a value encoded by encodeHeaderValue(). Returns std::nullopt when \a value is invalid.
 */
[[nodiscard]] TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT std::optional<QString> decodeHeaderValue(const QByteArray &value);
}
}
