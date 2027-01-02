/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "mcpprotocolpingrequest.h"
#include "textautogeneratetextmcpprotocol_core_debug.h"
#include <QDebug>
#include <QJsonObject>

using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;
McpProtocolPingRequest::McpProtocolPingRequest() = default;

QByteArray McpProtocolPingRequest::type()
{
    return "ping"_ba;
}

bool McpProtocolPingRequest::operator==(const McpProtocolPingRequest &other) const = default;

QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolPingRequest &t)
{
    d.space() << "id:" << t.id();
    d.space() << "params:" << t.params();
    return d;
}

McpProtocolPingRequest McpProtocolPingRequest::fromJson(const QJsonObject &obj)
{
    McpProtocolPingRequest prompt;

    if (obj.value("jsonrpc"_L1).toString() != "2.0"_L1) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Field 'jsonrpc' must be '2.0', got: " << obj.value("jsonrpc"_L1).toString();
        return {};
    }
    if (obj.value("method"_L1).toString() != QString::fromLatin1(McpProtocolPingRequest::type())) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG)
            << "Field 'method' must be" << McpProtocolPingRequest::type() << ", got:" << obj.value("method"_L1).toString();
        return {};
    }
    if (const QJsonValue paramsValue = obj.value("params"_L1); paramsValue.isObject()) {
        prompt.setParams(McpProtocolRequestParams::fromJson(paramsValue.toObject()));
    }
    const QJsonValue idValue = obj.value("id"_L1);
    if (!idValue.isString() && !idValue.isDouble()) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolPingRequest: missing required field 'id'";
        return {};
    }
    prompt.setId(McpProtocolUtils::requestIdFromJson(idValue));
    return prompt;
}

QJsonObject McpProtocolPingRequest::toJson(const McpProtocolPingRequest &pingRequest)
{
    QJsonObject obj;
    obj["id"_L1] = McpProtocolUtils::requestIdToJson(pingRequest.id());
    obj["jsonrpc"_L1] = u"2.0"_s;
    obj["method"_L1] = QString::fromLatin1(McpProtocolPingRequest::type());
    if (pingRequest.params().has_value()) {
        obj["params"_L1] = McpProtocolRequestParams::toJson(*pingRequest.params());
    }
    return obj;
}

McpProtocolUtils::RequestId McpProtocolPingRequest::id() const
{
    return mId;
}

void McpProtocolPingRequest::setId(const McpProtocolUtils::RequestId &newId)
{
    mId = newId;
}

std::optional<McpProtocolRequestParams> McpProtocolPingRequest::params() const
{
    return mParams;
}

void McpProtocolPingRequest::setParams(std::optional<McpProtocolRequestParams> newParams)
{
    mParams = std::move(newParams);
}
