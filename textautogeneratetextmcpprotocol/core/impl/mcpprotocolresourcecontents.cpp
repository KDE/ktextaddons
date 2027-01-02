/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "mcpprotocolresourcecontents.h"
#include "textautogeneratetextmcpprotocol_core_debug.h"
#include <QDebug>
#include <QJsonObject>

using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;
McpProtocolResourceContents::McpProtocolResourceContents() = default;

bool McpProtocolResourceContents::operator==(const McpProtocolResourceContents &other) const = default;

QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolResourceContents &t)
{
    d.space() << "meta:" << t.meta();
    d.space() << "mimeType:" << t.mimeType();
    d.space() << "uri:" << t.uri();
    return d;
}

McpProtocolResourceContents McpProtocolResourceContents::fromJson(const QJsonObject &obj)
{
    McpProtocolResourceContents prompt;
    if (const QJsonValue metaValue = obj.value("_meta"_L1); metaValue.isObject()) {
        prompt.setMeta(McpProtocolMeta::fromJson(metaValue.toObject()));
    }
    if (obj.contains("mimeType"_L1)) {
        prompt.setMimeType(obj.value("mimeType"_L1).toString());
    }
    if (const QJsonValue uriValue = obj.value("uri"_L1); uriValue.isString() && !uriValue.toString().isEmpty()) {
        prompt.setUri(uriValue.toString());
    } else {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolResourceContents: missing required field 'uri'";
        return {};
    }
    return prompt;
}

QJsonObject McpProtocolResourceContents::toJson(const McpProtocolResourceContents &resourceContents)
{
    QJsonObject obj;
    if (resourceContents.meta().has_value()) {
        obj["_meta"_L1] = McpProtocolMeta::toJson(*resourceContents.meta());
    }
    obj["uri"_L1] = resourceContents.uri();
    if (resourceContents.mimeType().has_value()) {
        obj["mimeType"_L1] = *resourceContents.mimeType();
    }
    return obj;
}

std::optional<McpProtocolMeta> McpProtocolResourceContents::meta() const
{
    return mMeta;
}

void McpProtocolResourceContents::setMeta(std::optional<McpProtocolMeta> newMeta)
{
    mMeta = std::move(newMeta);
}

std::optional<QString> McpProtocolResourceContents::mimeType() const
{
    return mMimeType;
}

void McpProtocolResourceContents::setMimeType(std::optional<QString> newMimeType)
{
    mMimeType = std::move(newMimeType);
}

QString McpProtocolResourceContents::uri() const
{
    return mUri;
}

void McpProtocolResourceContents::setUri(const QString &newUri)
{
    mUri = newUri;
}
