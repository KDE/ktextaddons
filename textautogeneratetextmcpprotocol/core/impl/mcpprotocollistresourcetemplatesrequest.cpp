/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "mcpprotocollistresourcetemplatesrequest.h"
#include "textautogeneratetextmcpprotocol_core_debug.h"
#include <QDebug>
#include <QJsonObject>
#include <utility>

using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;
McpProtocolListResourceTemplatesRequest::McpProtocolListResourceTemplatesRequest() = default;

QByteArray McpProtocolListResourceTemplatesRequest::type()
{
    return "resources/templates/list"_ba;
}

bool McpProtocolListResourceTemplatesRequest::operator==(const McpProtocolListResourceTemplatesRequest &other) const = default;

QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolListResourceTemplatesRequest &t)
{
    d.space() << "params:" << t.params();
    d.space() << "id:" << t.id();
    return d;
}

McpProtocolListResourceTemplatesRequest McpProtocolListResourceTemplatesRequest::fromJson(const QJsonObject &obj)
{
    McpProtocolListResourceTemplatesRequest request;

    if (obj.value("jsonrpc"_L1).toString() != "2.0"_L1) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Field 'jsonrpc' must be '2.0', got: " << obj.value("jsonrpc"_L1).toString();
        return {};
    }
    if (obj.value("method"_L1).toString() != QString::fromLatin1(McpProtocolListResourceTemplatesRequest::type())) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolListResourceTemplatesRequest: field 'method' must be"
                                                       << McpProtocolListResourceTemplatesRequest::type() << "got:" << obj.value("method"_L1).toString();
        return {};
    }
    if (const QJsonValue paramsValue = obj.value("params"_L1); paramsValue.isObject()) {
        request.setParams(McpProtocolPaginatedRequestParams::fromJson(paramsValue.toObject()));
    }
    if (const QJsonValue idValue = obj.value("id"_L1); idValue.isString() || idValue.isDouble()) {
        request.setId(McpProtocolUtils::requestIdFromJson(idValue));
    } else {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolListResourceTemplatesRequest: missing required field 'id'";
        return {};
    }
    return request;
}

QJsonObject McpProtocolListResourceTemplatesRequest::toJson(const McpProtocolListResourceTemplatesRequest &request)
{
    QJsonObject obj;
    obj["id"_L1] = McpProtocolUtils::requestIdToJson(request.id());
    obj["jsonrpc"_L1] = u"2.0"_s;
    obj["method"_L1] = QString::fromLatin1(McpProtocolListResourceTemplatesRequest::type());
    if (request.params().has_value()) {
        obj["params"_L1] = McpProtocolPaginatedRequestParams::toJson(*request.params());
    }
    return obj;
}

McpProtocolUtils::RequestId McpProtocolListResourceTemplatesRequest::id() const
{
    return mId;
}

void McpProtocolListResourceTemplatesRequest::setId(const McpProtocolUtils::RequestId &newId)
{
    mId = newId;
}

std::optional<McpProtocolPaginatedRequestParams> McpProtocolListResourceTemplatesRequest::params() const
{
    return mParams;
}

void McpProtocolListResourceTemplatesRequest::setParams(std::optional<McpProtocolPaginatedRequestParams> newParams)
{
    mParams = std::move(newParams);
}
