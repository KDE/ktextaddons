/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "mcpprotocollisttoolsrequest.h"
#include "textautogeneratetextmcpprotocol_core_debug.h"
#include <QDebug>
#include <QJsonObject>
#include <utility>

using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;
McpProtocolListToolsRequest::McpProtocolListToolsRequest() = default;

QByteArray McpProtocolListToolsRequest::type()
{
    return "tools/list"_ba;
}

bool McpProtocolListToolsRequest::operator==(const McpProtocolListToolsRequest &other) const = default;

QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolListToolsRequest &t)
{
    d.space() << "params:" << t.params();
    d.space() << "id:" << t.id();
    return d;
}

McpProtocolListToolsRequest McpProtocolListToolsRequest::fromJson(const QJsonObject &obj)
{
    McpProtocolListToolsRequest request;

    if (obj.value("jsonrpc"_L1).toString() != "2.0"_L1) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Field 'jsonrpc' must be '2.0', got: " << obj.value("jsonrpc"_L1).toString();
        return {};
    }
    if (obj.value("method"_L1).toString() != QString::fromLatin1(McpProtocolListToolsRequest::type())) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG)
            << "McpProtocolListToolsRequest: field 'method' must be" << McpProtocolListToolsRequest::type() << "got:" << obj.value("method"_L1).toString();
        return {};
    }
    if (const QJsonValue paramsValue = obj.value("params"_L1); paramsValue.isObject()) {
        request.setParams(McpProtocolPaginatedRequestParams::fromJson(paramsValue.toObject()));
    }
    if (const QJsonValue idValue = obj.value("id"_L1); idValue.isString() || idValue.isDouble()) {
        request.setId(McpProtocolUtils::requestIdFromJson(idValue));
    } else {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolListToolsRequest: missing required field 'id'";
        return {};
    }
    return request;
}

QJsonObject McpProtocolListToolsRequest::toJson(const McpProtocolListToolsRequest &request)
{
    QJsonObject obj;
    obj["id"_L1] = McpProtocolUtils::requestIdToJson(request.id());
    obj["jsonrpc"_L1] = u"2.0"_s;
    obj["method"_L1] = QString::fromLatin1(McpProtocolListToolsRequest::type());
    if (request.params().has_value()) {
        obj["params"_L1] = McpProtocolPaginatedRequestParams::toJson(*request.params());
    }
    return obj;
}

McpProtocolUtils::RequestId McpProtocolListToolsRequest::id() const
{
    return mId;
}

void McpProtocolListToolsRequest::setId(const McpProtocolUtils::RequestId &newId)
{
    mId = newId;
}

std::optional<McpProtocolPaginatedRequestParams> McpProtocolListToolsRequest::params() const
{
    return mParams;
}

void McpProtocolListToolsRequest::setParams(std::optional<McpProtocolPaginatedRequestParams> newParams)
{
    mParams = std::move(newParams);
}
