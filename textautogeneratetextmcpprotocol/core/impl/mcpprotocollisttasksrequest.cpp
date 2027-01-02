/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "mcpprotocollisttasksrequest.h"
#include "textautogeneratetextmcpprotocol_core_debug.h"
#include <QDebug>
#include <QJsonObject>
#include <utility>

using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;
McpProtocolListTasksRequest::McpProtocolListTasksRequest() = default;

QByteArray McpProtocolListTasksRequest::type()
{
    return "tasks/list"_ba;
}

bool McpProtocolListTasksRequest::operator==(const McpProtocolListTasksRequest &other) const = default;

QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolListTasksRequest &t)
{
    d.space() << "params:" << t.params();
    d.space() << "id:" << t.id();
    return d;
}

McpProtocolListTasksRequest McpProtocolListTasksRequest::fromJson(const QJsonObject &obj)
{
    McpProtocolListTasksRequest request;

    if (obj.value("jsonrpc"_L1).toString() != "2.0"_L1) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Field 'jsonrpc' must be '2.0', got: " << obj.value("jsonrpc"_L1).toString();
        return {};
    }
    if (obj.value("method"_L1).toString() != QString::fromLatin1(McpProtocolListTasksRequest::type())) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG)
            << "McpProtocolListTasksRequest: field 'method' must be" << McpProtocolListTasksRequest::type() << "got:" << obj.value("method"_L1).toString();
        return {};
    }
    if (const QJsonValue paramsValue = obj.value("params"_L1); paramsValue.isObject()) {
        request.setParams(McpProtocolPaginatedRequestParams::fromJson(paramsValue.toObject()));
    }
    if (const QJsonValue idValue = obj.value("id"_L1); idValue.isString() || idValue.isDouble()) {
        request.setId(McpProtocolUtils::requestIdFromJson(idValue));
    } else {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolListTasksRequest: missing required field 'id'";
        return {};
    }
    return request;
}

QJsonObject McpProtocolListTasksRequest::toJson(const McpProtocolListTasksRequest &request)
{
    QJsonObject obj;
    obj["id"_L1] = McpProtocolUtils::requestIdToJson(request.id());
    obj["jsonrpc"_L1] = u"2.0"_s;
    obj["method"_L1] = QString::fromLatin1(McpProtocolListTasksRequest::type());
    if (request.params().has_value()) {
        obj["params"_L1] = McpProtocolPaginatedRequestParams::toJson(*request.params());
    }
    return obj;
}

McpProtocolUtils::RequestId McpProtocolListTasksRequest::id() const
{
    return mId;
}

void McpProtocolListTasksRequest::setId(const McpProtocolUtils::RequestId &newId)
{
    mId = newId;
}

std::optional<McpProtocolPaginatedRequestParams> McpProtocolListTasksRequest::params() const
{
    return mParams;
}

void McpProtocolListTasksRequest::setParams(std::optional<McpProtocolPaginatedRequestParams> newParams)
{
    mParams = std::move(newParams);
}
