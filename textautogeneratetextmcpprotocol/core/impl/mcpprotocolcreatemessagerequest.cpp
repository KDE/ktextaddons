/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "mcpprotocolcreatemessagerequest.h"
#include "textautogeneratetextmcpprotocol_core_debug.h"
#include <QDebug>
#include <QJsonObject>
#include <utility>

using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;
McpProtocolCreateMessageRequest::McpProtocolCreateMessageRequest() = default;

QByteArray McpProtocolCreateMessageRequest::type()
{
    return "sampling/createMessage"_ba;
}

bool McpProtocolCreateMessageRequest::operator==(const McpProtocolCreateMessageRequest &other) const = default;

QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolCreateMessageRequest &t)
{
    d.space() << "params:" << t.params();
    d.space() << "id:" << t.id();
    return d;
}

McpProtocolCreateMessageRequest McpProtocolCreateMessageRequest::fromJson(const QJsonObject &obj)
{
    McpProtocolCreateMessageRequest request;

    if (obj.value("jsonrpc"_L1).toString() != "2.0"_L1) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Field 'jsonrpc' must be '2.0', got: " << obj.value("jsonrpc"_L1).toString();
        return {};
    }
    if (obj.value("method"_L1).toString() != QString::fromLatin1(McpProtocolCreateMessageRequest::type())) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolCreateMessageRequest: field 'method' must be" << McpProtocolCreateMessageRequest::type()
                                                       << "got:" << obj.value("method"_L1).toString();
        return {};
    }
    const QJsonValue idValue = obj.value("id"_L1);
    if (!McpProtocolUtils::isValidRequestId(idValue)) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolCreateMessageRequest: missing or invalid required field 'id'";
        return {};
    }
    request.setId(McpProtocolUtils::requestIdFromJson(idValue));
    const QJsonValue paramsValue = obj.value("params"_L1);
    if (!paramsValue.isObject()) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolCreateMessageRequest: missing required field 'params'";
        return {};
    }
    McpProtocolCreateMessageRequestParams params = McpProtocolCreateMessageRequestParams::fromJson(paramsValue.toObject());
    if (!params.isValid()) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolCreateMessageRequest: invalid field 'params'";
        return {};
    }
    request.setParams(std::move(params));
    return request;
}

QJsonObject McpProtocolCreateMessageRequest::toJson(const McpProtocolCreateMessageRequest &request)
{
    QJsonObject obj;
    obj["id"_L1] = McpProtocolUtils::requestIdToJson(request.id());
    obj["jsonrpc"_L1] = u"2.0"_s;
    obj["method"_L1] = QString::fromLatin1(McpProtocolCreateMessageRequest::type());
    obj["params"_L1] = McpProtocolCreateMessageRequestParams::toJson(request.params());
    return obj;
}

McpProtocolUtils::RequestId McpProtocolCreateMessageRequest::id() const
{
    return mId;
}

void McpProtocolCreateMessageRequest::setId(const McpProtocolUtils::RequestId &newId)
{
    mId = newId;
}

McpProtocolCreateMessageRequestParams McpProtocolCreateMessageRequest::params() const
{
    return mParams;
}

void McpProtocolCreateMessageRequest::setParams(McpProtocolCreateMessageRequestParams newParams)
{
    mParams = std::move(newParams);
}
