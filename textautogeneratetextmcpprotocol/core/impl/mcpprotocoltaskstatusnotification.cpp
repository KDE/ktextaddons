/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "mcpprotocoltaskstatusnotification.h"
#include "textautogeneratetextmcpprotocol_core_debug.h"
#include <QDebug>
#include <QJsonObject>

using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;
McpProtocolTaskStatusNotification::McpProtocolTaskStatusNotification() = default;

QByteArray McpProtocolTaskStatusNotification::type()
{
    return "notifications/tasks/status"_ba;
}

bool McpProtocolTaskStatusNotification::operator==(const McpProtocolTaskStatusNotification &other) const = default;

QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolTaskStatusNotification &t)
{
    d.space() << "params:" << t.params();
    return d;
}

McpProtocolTaskStatusNotification McpProtocolTaskStatusNotification::fromJson(const QJsonObject &obj)
{
    McpProtocolTaskStatusNotification prompt;
    if (obj.value("jsonrpc"_L1).toString() != "2.0"_L1) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Field 'jsonrpc' must be '2.0', got: " << obj.value("jsonrpc"_L1).toString();
        return {};
    }
    if (obj.value("method"_L1).toString() != QString::fromLatin1(McpProtocolTaskStatusNotification::type())) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG)
            << "Field 'method' must be" << McpProtocolTaskStatusNotification::type() << ", got:" << obj.value("method"_L1).toString();
        return {};
    }
    if (const QJsonValue paramsValue = obj.value("params"_L1); paramsValue.isObject()) {
        const McpProtocolTaskStatusNotificationParams params = McpProtocolTaskStatusNotificationParams::fromJson(paramsValue.toObject());
        if (!params.isValid()) {
            qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolTaskStatusNotification: invalid field 'params'";
            return {};
        }
        prompt.setParams(params);
    } else {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolTaskStatusNotification: missing required field 'params'";
        return {};
    }
    return prompt;
}

QJsonObject McpProtocolTaskStatusNotification::toJson(const McpProtocolTaskStatusNotification &taskStatusNotification)
{
    QJsonObject obj;
    obj["jsonrpc"_L1] = u"2.0"_s;
    obj["method"_L1] = QString::fromLatin1(McpProtocolTaskStatusNotification::type());
    obj["params"_L1] = McpProtocolTaskStatusNotificationParams::toJson(taskStatusNotification.params());
    return obj;
}

McpProtocolTaskStatusNotificationParams McpProtocolTaskStatusNotification::params() const
{
    return mParams;
}

void McpProtocolTaskStatusNotification::setParams(const McpProtocolTaskStatusNotificationParams &newParams)
{
    mParams = newParams;
}
