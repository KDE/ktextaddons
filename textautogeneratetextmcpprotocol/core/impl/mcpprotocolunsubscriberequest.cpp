/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "mcpprotocolunsubscriberequest.h"
#include "textautogeneratetextmcpprotocol_core_debug.h"
#include <QDebug>
#include <QJsonObject>
using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;
McpProtocolUnsubscribeRequest::McpProtocolUnsubscribeRequest() = default;

QByteArray McpProtocolUnsubscribeRequest::type()
{
    return "resources/unsubscribe"_ba;
}

bool McpProtocolUnsubscribeRequest::operator==(const McpProtocolUnsubscribeRequest &other) const = default;

QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolUnsubscribeRequest &t)
{
    d.space() << "params:" << t.params();
    d.space() << "id:" << t.id();
    return d;
}

McpProtocolUnsubscribeRequest McpProtocolUnsubscribeRequest::fromJson(const QJsonObject &obj)
{
    McpProtocolUnsubscribeRequest prompt;

    if (obj.value("jsonrpc"_L1).toString() != "2.0"_L1) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Field 'jsonrpc' must be '2.0', got: " << obj.value("jsonrpc"_L1).toString();
        return {};
    }
    if (obj.value("method"_L1).toString() != QString::fromLatin1(McpProtocolUnsubscribeRequest::type())) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG)
            << "Field 'method' must be" << McpProtocolUnsubscribeRequest::type() << ", got:" << obj.value("method"_L1).toString();
        return {};
    }
    if (const QJsonValue paramsValue = obj.value("params"_L1); paramsValue.isObject()) {
        const McpProtocolUnsubscribeRequestParams params = McpProtocolUnsubscribeRequestParams::fromJson(paramsValue.toObject());
        if (!params.isValid()) {
            qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolUnsubscribeRequest: invalid field 'params'";
            return {};
        }
        prompt.setParams(params);
    } else {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolUnsubscribeRequest: missing required field 'params'";
        return {};
    }
    if (const QJsonValue idValue = obj.value("id"_L1); idValue.isString() || idValue.isDouble()) {
        prompt.setId(McpProtocolUtils::requestIdFromJson(idValue));
    } else {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolUnsubscribeRequest: missing required field 'id'";
        return {};
    }
    return prompt;
}

QJsonObject McpProtocolUnsubscribeRequest::toJson(const McpProtocolUnsubscribeRequest &unsubscribeRequest)
{
    QJsonObject obj;
    obj["id"_L1] = McpProtocolUtils::requestIdToJson(unsubscribeRequest.id());
    obj["jsonrpc"_L1] = u"2.0"_s;
    obj["method"_L1] = QString::fromLatin1(McpProtocolUnsubscribeRequest::type());
    obj["params"_L1] = McpProtocolUnsubscribeRequestParams::toJson(unsubscribeRequest.params());
    return obj;
}

McpProtocolUtils::RequestId McpProtocolUnsubscribeRequest::id() const
{
    return mId;
}

void McpProtocolUnsubscribeRequest::setId(const McpProtocolUtils::RequestId &newId)
{
    mId = newId;
}

McpProtocolUnsubscribeRequestParams McpProtocolUnsubscribeRequest::params() const
{
    return mParams;
}

void McpProtocolUnsubscribeRequest::setParams(const McpProtocolUnsubscribeRequestParams &newParams)
{
    mParams = newParams;
}
