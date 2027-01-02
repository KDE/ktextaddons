/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "mcpprotocolresourceupdatednotificationparams.h"
#include "textautogeneratetextmcpprotocol_core_debug.h"
#include <QDebug>
#include <QJsonObject>

using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;
McpProtocolResourceUpdatedNotificationParams::McpProtocolResourceUpdatedNotificationParams() = default;

bool McpProtocolResourceUpdatedNotificationParams::operator==(const McpProtocolResourceUpdatedNotificationParams &other) const = default;

bool McpProtocolResourceUpdatedNotificationParams::isValid() const
{
    return !mUri.isEmpty();
}

QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolResourceUpdatedNotificationParams &t)
{
    d.space() << "meta:" << t.meta();
    d.space() << "uri:" << t.uri();
    return d;
}

McpProtocolResourceUpdatedNotificationParams McpProtocolResourceUpdatedNotificationParams::fromJson(const QJsonObject &obj)
{
    McpProtocolResourceUpdatedNotificationParams prompt;
    if (const QJsonValue metaValue = obj.value("_meta"_L1); metaValue.isObject()) {
        prompt.setMeta(McpProtocolMeta::fromJson(metaValue.toObject()));
    }
    if (const QJsonValue uriValue = obj.value("uri"_L1); uriValue.isString() && !uriValue.toString().isEmpty()) {
        prompt.setUri(uriValue.toString());
    } else {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolResourceUpdatedNotificationParams: missing required field 'uri'";
        return {};
    }
    return prompt;
}

QJsonObject McpProtocolResourceUpdatedNotificationParams::toJson(const McpProtocolResourceUpdatedNotificationParams &resourceUpdatedNotificationParams)
{
    QJsonObject obj;
    if (resourceUpdatedNotificationParams.meta().has_value()) {
        obj["_meta"_L1] = McpProtocolMeta::toJson(*resourceUpdatedNotificationParams.meta());
    }
    obj["uri"_L1] = resourceUpdatedNotificationParams.uri();
    return obj;
}

std::optional<McpProtocolMeta> McpProtocolResourceUpdatedNotificationParams::meta() const
{
    return mMeta;
}

void McpProtocolResourceUpdatedNotificationParams::setMeta(std::optional<McpProtocolMeta> newMeta)
{
    mMeta = std::move(newMeta);
}

QString McpProtocolResourceUpdatedNotificationParams::uri() const
{
    return mUri;
}

void McpProtocolResourceUpdatedNotificationParams::setUri(const QString &newUri)
{
    mUri = newUri;
}
