/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "mcpprotocoljsonrpcerrorresponse.h"
#include "textautogeneratetextmcpprotocol_core_debug.h"
#include <QDebug>
#include <QJsonObject>
#include <utility>

using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;
McpProtocolJSONRPCErrorResponse::McpProtocolJSONRPCErrorResponse() = default;

bool McpProtocolJSONRPCErrorResponse::operator==(const McpProtocolJSONRPCErrorResponse &other) const = default;

QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolJSONRPCErrorResponse &t)
{
    d.space() << "error:" << t.error();
    d.space() << "id:" << t.id();
    return d;
}

McpProtocolJSONRPCErrorResponse McpProtocolJSONRPCErrorResponse::fromJson(const QJsonObject &obj)
{
    McpProtocolJSONRPCErrorResponse response;
    if (obj.value("jsonrpc"_L1).toString() != u"2.0"_s) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Field 'jsonrpc' must be '2.0', got: " << obj.value("jsonrpc"_L1).toString();
        return {};
    }
    if (const QJsonValue errorValue = obj.value("error"_L1); errorValue.isObject()) {
        McpProtocolError error = McpProtocolError::fromJson(errorValue.toObject());
        if (!error.isValid()) {
            qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolJSONRPCErrorResponse: invalid field 'error'";
            return {};
        }
        response.setError(std::move(error));
    } else {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolJSONRPCErrorResponse: missing required field 'error'";
        return {};
    }
    // id is null when server can't read request id (parse error)
    if (const QJsonValue idValue = obj.value("id"_L1); idValue.isString() || idValue.isDouble()) {
        response.setId(TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::requestIdFromJson(idValue));
    }
    return response;
}

QJsonObject McpProtocolJSONRPCErrorResponse::toJson(const McpProtocolJSONRPCErrorResponse &response)
{
    QJsonObject obj;
    obj["error"_L1] = McpProtocolError::toJson(response.error());
    obj["jsonrpc"_L1] = u"2.0"_s;
    // JSON-RPC: id is required, null when it can't be determined (parse error…)
    obj["id"_L1] =
        response.id().has_value() ? TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::requestIdToJson(*response.id()) : QJsonValue(QJsonValue::Null);
    return obj;
}

McpProtocolError McpProtocolJSONRPCErrorResponse::error() const
{
    return mError;
}

void McpProtocolJSONRPCErrorResponse::setError(McpProtocolError newError)
{
    mError = std::move(newError);
}

std::optional<McpProtocolUtils::RequestId> McpProtocolJSONRPCErrorResponse::id() const
{
    return mId;
}

void McpProtocolJSONRPCErrorResponse::setId(std::optional<McpProtocolUtils::RequestId> newId)
{
    mId = std::move(newId);
}
