/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "mcpprotocolprogressnotification.h"
#include "textautogeneratetextmcpprotocol_core_debug.h"
#include <QDebug>
#include <QJsonObject>
using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;
McpProtocolProgressNotification::McpProtocolProgressNotification() = default;

QByteArray McpProtocolProgressNotification::type()
{
    return "notifications/progress"_ba;
}

bool McpProtocolProgressNotification::operator==(const McpProtocolProgressNotification &other) const = default;

QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolProgressNotification &t)
{
    d.space() << "params:" << t.params();
    return d;
}

McpProtocolProgressNotification McpProtocolProgressNotification::fromJson(const QJsonObject &obj)
{
    McpProtocolProgressNotification prompt;

    if (obj.value("jsonrpc"_L1).toString() != "2.0"_L1) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Field 'jsonrpc' must be '2.0', got: " << obj.value("jsonrpc"_L1).toString();
        return {};
    }
    if (obj.value("method"_L1).toString() != QString::fromLatin1(McpProtocolProgressNotification::type())) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG)
            << "Field 'method' must be" << McpProtocolProgressNotification::type() << ", got:" << obj.value("method"_L1).toString();
        return {};
    }
    if (const QJsonValue paramsValue = obj.value("params"_L1); paramsValue.isObject()) {
        McpProtocolProgressNotificationParams params = McpProtocolProgressNotificationParams::fromJson(paramsValue.toObject());
        if (!params.isValid()) {
            qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolProgressNotification: invalid field 'params'";
            return {};
        }
        prompt.setParams(std::move(params));
    } else {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolProgressNotification: missing required field 'params'";
        return {};
    }
    return prompt;
}

QJsonObject McpProtocolProgressNotification::toJson(const McpProtocolProgressNotification &progressNotification)
{
    QJsonObject obj;
    obj["jsonrpc"_L1] = u"2.0"_s;
    obj["method"_L1] = QString::fromLatin1(McpProtocolProgressNotification::type());
    obj["params"_L1] = McpProtocolProgressNotificationParams::toJson(progressNotification.params());
    return obj;
}

McpProtocolProgressNotificationParams McpProtocolProgressNotification::params() const
{
    return mParams;
}

void McpProtocolProgressNotification::setParams(McpProtocolProgressNotificationParams newParams)
{
    mParams = std::move(newParams);
}
