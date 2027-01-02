/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "mcpprotocolsetlevelrequest.h"
#include "textautogeneratetextmcpprotocol_core_debug.h"
#include <QDebug>
#include <QJsonObject>

using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;
McpProtocolSetLevelRequest::McpProtocolSetLevelRequest() = default;

QByteArray McpProtocolSetLevelRequest::type()
{
    return "logging/setLevel"_ba;
}

bool McpProtocolSetLevelRequest::operator==(const McpProtocolSetLevelRequest &other) const = default;

QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolSetLevelRequest &t)
{
    d.space() << "params:" << t.params();
    d.space() << "id:" << t.id();
    return d;
}

McpProtocolSetLevelRequest McpProtocolSetLevelRequest::fromJson(const QJsonObject &obj)
{
    McpProtocolSetLevelRequest prompt;

    if (obj.value("jsonrpc"_L1).toString() != "2.0"_L1) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Field 'jsonrpc' must be '2.0', got: " << obj.value("jsonrpc"_L1).toString();
        return {};
    }
    if (obj.value("method"_L1).toString() != QString::fromLatin1(McpProtocolSetLevelRequest::type())) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG)
            << "Field 'method' must be" << McpProtocolSetLevelRequest::type() << ", got:" << obj.value("method"_L1).toString();
        return {};
    }
    if (const QJsonValue paramsValue = obj.value("params"_L1); paramsValue.isObject()) {
        const McpProtocolSetLevelRequestParams params = McpProtocolSetLevelRequestParams::fromJson(paramsValue.toObject());
        if (!params.isValid()) {
            qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolSetLevelRequest: invalid field 'params'";
            return {};
        }
        prompt.setParams(params);
    } else {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolSetLevelRequest: missing required field 'params'";
        return {};
    }
    if (const QJsonValue idValue = obj.value("id"_L1); idValue.isString() || idValue.isDouble()) {
        prompt.setId(McpProtocolUtils::requestIdFromJson(idValue));
    } else {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolSetLevelRequest: missing required field 'id'";
        return {};
    }
    return prompt;
}

QJsonObject McpProtocolSetLevelRequest::toJson(const McpProtocolSetLevelRequest &setLevelRequest)
{
    QJsonObject obj;
    obj["id"_L1] = McpProtocolUtils::requestIdToJson(setLevelRequest.id());
    obj["jsonrpc"_L1] = u"2.0"_s;
    obj["method"_L1] = QString::fromLatin1(McpProtocolSetLevelRequest::type());
    obj["params"_L1] = McpProtocolSetLevelRequestParams::toJson(setLevelRequest.params());
    return obj;
}

McpProtocolUtils::RequestId McpProtocolSetLevelRequest::id() const
{
    return mId;
}

void McpProtocolSetLevelRequest::setId(const McpProtocolUtils::RequestId &newId)
{
    mId = newId;
}

McpProtocolSetLevelRequestParams McpProtocolSetLevelRequest::params() const
{
    return mParams;
}

void McpProtocolSetLevelRequest::setParams(const McpProtocolSetLevelRequestParams &newParams)
{
    mParams = newParams;
}
