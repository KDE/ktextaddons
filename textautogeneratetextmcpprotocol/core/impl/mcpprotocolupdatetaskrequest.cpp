/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "mcpprotocolupdatetaskrequest.h"
#include "textautogeneratetextmcpprotocol_core_debug.h"
#include <QDebug>
#include <utility>

using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;
McpProtocolUpdateTaskRequest::McpProtocolUpdateTaskRequest() = default;

QByteArray McpProtocolUpdateTaskRequest::type()
{
    return "tasks/update"_ba;
}

bool McpProtocolUpdateTaskRequest::operator==(const McpProtocolUpdateTaskRequest &other) const = default;
bool McpProtocolUpdateTaskRequest::Params::operator==(const McpProtocolUpdateTaskRequest::Params &other) const = default;

QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolUpdateTaskRequest &t)
{
    d.space() << "id:" << t.id();
    d.space() << "params:" << t.params();
    return d;
}

QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolUpdateTaskRequest::Params &t)
{
    d.space() << "taskId:" << t.taskId();
    d.space() << "inputResponses:" << t.inputResponses();
    return d;
}

McpProtocolUpdateTaskRequest::Params McpProtocolUpdateTaskRequest::Params::fromJson(const QJsonObject &obj)
{
    if (!obj.value("taskId"_L1).isString()) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolUpdateTaskRequest::Params: missing required field 'taskId'";
        return {};
    }
    if (!obj.value("inputResponses"_L1).isObject()) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolUpdateTaskRequest::Params: missing required field 'inputResponses'";
        return {};
    }
    McpProtocolUpdateTaskRequest::Params result;
    result.setTaskId(obj.value("taskId"_L1).toString());
    result.setInputResponses(obj.value("inputResponses"_L1).toObject());
    return result;
}

QJsonObject McpProtocolUpdateTaskRequest::Params::toJson(const McpProtocolUpdateTaskRequest::Params &params)
{
    QJsonObject obj;
    obj["taskId"_L1] = params.taskId();
    obj["inputResponses"_L1] = params.inputResponses();
    return obj;
}

McpProtocolUpdateTaskRequest McpProtocolUpdateTaskRequest::fromJson(const QJsonObject &obj)
{
    McpProtocolUpdateTaskRequest request;
    if (const QJsonValue idValue = obj.value("id"_L1); idValue.isString() || idValue.isDouble()) {
        request.setId(McpProtocolUtils::requestIdFromJson(idValue));
    } else {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolUpdateTaskRequest: missing required field 'id'";
        return {};
    }
    if (obj.value("jsonrpc"_L1).toString() != "2.0"_L1) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Field 'jsonrpc' must be '2.0', got: " << obj.value("jsonrpc"_L1).toString();
        return {};
    }
    if (obj.value("method"_L1).toString() != QString::fromLatin1(McpProtocolUpdateTaskRequest::type())) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG)
            << "McpProtocolUpdateTaskRequest: field 'method' must be" << McpProtocolUpdateTaskRequest::type() << "got:" << obj.value("method"_L1).toString();
        return {};
    }
    if (const QJsonValue paramsValue = obj.value("params"_L1); paramsValue.isObject()) {
        McpProtocolUpdateTaskRequest::Params params = McpProtocolUpdateTaskRequest::Params::fromJson(paramsValue.toObject());
        if (params == McpProtocolUpdateTaskRequest::Params()) {
            qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolUpdateTaskRequest: invalid field 'params'";
            return {};
        }
        request.setParams(std::move(params));
    } else {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolUpdateTaskRequest: missing required field 'params'";
        return {};
    }
    return request;
}

QJsonObject McpProtocolUpdateTaskRequest::toJson(const McpProtocolUpdateTaskRequest &request)
{
    QJsonObject obj;
    obj["id"_L1] = McpProtocolUtils::requestIdToJson(request.id());
    obj["jsonrpc"_L1] = u"2.0"_s;
    obj["method"_L1] = QString::fromLatin1(McpProtocolUpdateTaskRequest::type());
    obj["params"_L1] = McpProtocolUpdateTaskRequest::Params::toJson(request.params());
    return obj;
}

McpProtocolUtils::RequestId McpProtocolUpdateTaskRequest::id() const
{
    return mId;
}

void McpProtocolUpdateTaskRequest::setId(const McpProtocolUtils::RequestId &newId)
{
    mId = newId;
}

McpProtocolUpdateTaskRequest::Params McpProtocolUpdateTaskRequest::params() const
{
    return mParams;
}

void McpProtocolUpdateTaskRequest::setParams(Params newParams)
{
    mParams = std::move(newParams);
}

QString McpProtocolUpdateTaskRequest::Params::taskId() const
{
    return mTaskId;
}

void McpProtocolUpdateTaskRequest::Params::setTaskId(const QString &newTaskId)
{
    mTaskId = newTaskId;
}

QJsonObject McpProtocolUpdateTaskRequest::Params::inputResponses() const
{
    return mInputResponses;
}

void McpProtocolUpdateTaskRequest::Params::setInputResponses(const QJsonObject &newInputResponses)
{
    mInputResponses = newInputResponses;
}
