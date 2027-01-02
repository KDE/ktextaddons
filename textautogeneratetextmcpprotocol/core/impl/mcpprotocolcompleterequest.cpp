/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "mcpprotocolcompleterequest.h"
#include "textautogeneratetextmcpprotocol_core_debug.h"
#include <QDebug>
#include <QJsonObject>
#include <utility>
using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;
McpProtocolCompleteRequest::McpProtocolCompleteRequest() = default;

QByteArray McpProtocolCompleteRequest::type()
{
    return "completion/complete"_ba;
}

bool McpProtocolCompleteRequest::operator==(const McpProtocolCompleteRequest &other) const = default;

QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolCompleteRequest &t)
{
    d.space() << "params:" << t.params();
    d.space() << "id:" << t.id();
    return d;
}

McpProtocolCompleteRequest McpProtocolCompleteRequest::fromJson(const QJsonObject &obj)
{
    McpProtocolCompleteRequest request;

    if (obj.value("jsonrpc"_L1).toString() != "2.0"_L1) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Field 'jsonrpc' must be '2.0', got: " << obj.value("jsonrpc"_L1).toString();
        return {};
    }
    if (obj.value("method"_L1).toString() != QString::fromLatin1(McpProtocolCompleteRequest::type())) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG)
            << "McpProtocolCompleteRequest: field 'method' must be" << McpProtocolCompleteRequest::type() << "got:" << obj.value("method"_L1).toString();
        return {};
    }
    const QJsonValue idValue = obj.value("id"_L1);
    if (!McpProtocolUtils::isValidRequestId(idValue)) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolCompleteRequest: missing or invalid required field 'id'";
        return {};
    }
    request.setId(McpProtocolUtils::requestIdFromJson(idValue));
    const QJsonValue paramsValue = obj.value("params"_L1);
    if (!paramsValue.isObject()) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolCompleteRequest: missing required field 'params'";
        return {};
    }
    McpProtocolCompleteRequestParams params = McpProtocolCompleteRequestParams::fromJson(paramsValue.toObject());
    if (!params.isValid()) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolCompleteRequest: invalid field 'params'";
        return {};
    }
    request.setParams(std::move(params));
    return request;
}

QJsonObject McpProtocolCompleteRequest::toJson(const McpProtocolCompleteRequest &request)
{
    QJsonObject obj;
    obj["id"_L1] = McpProtocolUtils::requestIdToJson(request.id());
    obj["jsonrpc"_L1] = u"2.0"_s;
    obj["method"_L1] = QString::fromLatin1(McpProtocolCompleteRequest::type());
    obj["params"_L1] = McpProtocolCompleteRequestParams::toJson(request.params());
    return obj;
}

McpProtocolUtils::RequestId McpProtocolCompleteRequest::id() const
{
    return mId;
}

void McpProtocolCompleteRequest::setId(const McpProtocolUtils::RequestId &newId)
{
    mId = newId;
}

McpProtocolCompleteRequestParams McpProtocolCompleteRequest::params() const
{
    return mParams;
}

void McpProtocolCompleteRequest::setParams(McpProtocolCompleteRequestParams newParams)
{
    mParams = std::move(newParams);
}
