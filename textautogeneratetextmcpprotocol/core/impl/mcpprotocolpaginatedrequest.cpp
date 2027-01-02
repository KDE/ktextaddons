/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "mcpprotocolpaginatedrequest.h"
#include "textautogeneratetextmcpprotocol_core_debug.h"
#include <QDebug>
#include <QJsonObject>

using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;
McpProtocolPaginatedRequest::McpProtocolPaginatedRequest() = default;

bool McpProtocolPaginatedRequest::operator==(const McpProtocolPaginatedRequest &other) const = default;

QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolPaginatedRequest &t)
{
    d.space() << "id:" << t.id();
    d.space() << "method:" << t.method();
    d.space() << "params:" << t.params();
    return d;
}

McpProtocolPaginatedRequest McpProtocolPaginatedRequest::fromJson(const QJsonObject &obj)
{
    McpProtocolPaginatedRequest prompt;

    if (obj.value("jsonrpc"_L1).toString() != "2.0"_L1) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Field 'jsonrpc' must be '2.0', got: " << obj.value("jsonrpc"_L1).toString();
        return {};
    }
    if (const QJsonValue methodValue = obj.value("method"_L1); methodValue.isString() && !methodValue.toString().isEmpty()) {
        prompt.setMethod(methodValue.toString());
    } else {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolPaginatedRequest: missing required field 'method'";
        return {};
    }
    if (const QJsonValue paramsValue = obj.value("params"_L1); paramsValue.isObject()) {
        prompt.setParams(McpProtocolPaginatedRequestParams::fromJson(paramsValue.toObject()));
    }
    const QJsonValue idValue = obj.value("id"_L1);
    if (!idValue.isString() && !idValue.isDouble()) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolPaginatedRequest: missing required field 'id'";
        return {};
    }
    prompt.setId(McpProtocolUtils::requestIdFromJson(idValue));
    return prompt;
}

QJsonObject McpProtocolPaginatedRequest::toJson(const McpProtocolPaginatedRequest &paginatedRequest)
{
    QJsonObject obj;
    obj["id"_L1] = McpProtocolUtils::requestIdToJson(paginatedRequest.id());
    obj["jsonrpc"_L1] = u"2.0"_s;
    obj["method"_L1] = paginatedRequest.method();
    if (paginatedRequest.params().has_value()) {
        obj["params"_L1] = McpProtocolPaginatedRequestParams::toJson(*paginatedRequest.params());
    }
    return obj;
}

McpProtocolUtils::RequestId McpProtocolPaginatedRequest::id() const
{
    return mId;
}

void McpProtocolPaginatedRequest::setId(const McpProtocolUtils::RequestId &newId)
{
    mId = newId;
}

std::optional<McpProtocolPaginatedRequestParams> McpProtocolPaginatedRequest::params() const
{
    return mParams;
}

void McpProtocolPaginatedRequest::setParams(std::optional<McpProtocolPaginatedRequestParams> newParams)
{
    mParams = std::move(newParams);
}

QString McpProtocolPaginatedRequest::method() const
{
    return mMethod;
}

void McpProtocolPaginatedRequest::setMethod(const QString &newMethod)
{
    mMethod = newMethod;
}
