/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "mcpprotocolresourceupdatednotification.h"
#include "textautogeneratetextmcpprotocol_core_debug.h"
#include <QJsonObject>

using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;
McpProtocolResourceUpdatedNotification::McpProtocolResourceUpdatedNotification() = default;

QByteArray McpProtocolResourceUpdatedNotification::type()
{
    return "notifications/resources/updated"_ba;
}

bool McpProtocolResourceUpdatedNotification::operator==(const McpProtocolResourceUpdatedNotification &other) const = default;

QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolResourceUpdatedNotification &t)
{
    d.space() << "param:" << t.params();
    return d;
}

McpProtocolResourceUpdatedNotification McpProtocolResourceUpdatedNotification::fromJson(const QJsonObject &obj)
{
    McpProtocolResourceUpdatedNotification prompt;

    if (obj.value("jsonrpc"_L1).toString() != "2.0"_L1) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Field 'jsonrpc' must be '2.0', got: " << obj.value("jsonrpc"_L1).toString();
        return {};
    }
    if (obj.value("method"_L1).toString() != QString::fromLatin1(McpProtocolResourceUpdatedNotification::type())) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG)
            << "Field 'method' must be" << McpProtocolResourceUpdatedNotification::type() << ", got:" << obj.value("method"_L1).toString();
        return {};
    }
    if (const QJsonValue paramsValue = obj.value("params"_L1); paramsValue.isObject()) {
        const McpProtocolResourceUpdatedNotificationParams params = McpProtocolResourceUpdatedNotificationParams::fromJson(paramsValue.toObject());
        if (!params.isValid()) {
            qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolResourceUpdatedNotification: invalid field 'params'";
            return {};
        }
        prompt.setParams(params);
    } else {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolResourceUpdatedNotification: missing required field 'params'";
        return {};
    }
    return prompt;
}

QJsonObject McpProtocolResourceUpdatedNotification::toJson(const McpProtocolResourceUpdatedNotification &resourceUpdatedNotification)
{
    QJsonObject obj;
    obj["jsonrpc"_L1] = u"2.0"_s;
    obj["method"_L1] = QString::fromLatin1(McpProtocolResourceUpdatedNotification::type());
    obj["params"_L1] = McpProtocolResourceUpdatedNotificationParams::toJson(resourceUpdatedNotification.params());
    return obj;
}

McpProtocolResourceUpdatedNotificationParams McpProtocolResourceUpdatedNotification::params() const
{
    return mParams;
}

void McpProtocolResourceUpdatedNotification::setParams(const McpProtocolResourceUpdatedNotificationParams &newParams)
{
    mParams = newParams;
}
