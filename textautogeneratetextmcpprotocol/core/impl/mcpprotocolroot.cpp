/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "mcpprotocolroot.h"
#include "textautogeneratetextmcpprotocol_core_debug.h"
#include <QDebug>
#include <QJsonObject>

using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;
McpProtocolRoot::McpProtocolRoot() = default;

bool McpProtocolRoot::operator==(const McpProtocolRoot &other) const = default;

bool McpProtocolRoot::isValid() const
{
    return !mUri.isEmpty();
}

QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolRoot &t)
{
    d.space() << "uri:" << t.uri();
    d.space() << "name:" << t.name();
    d.space() << "meta:" << t.meta();
    return d;
}

McpProtocolRoot McpProtocolRoot::fromJson(const QJsonObject &obj)
{
    McpProtocolRoot text;
    if (obj.contains("name"_L1)) {
        text.setName(obj.value("name"_L1).toString());
    }
    if (const QJsonValue uriValue = obj.value("uri"_L1); uriValue.isString() && !uriValue.toString().isEmpty()) {
        text.setUri(uriValue.toString());
    } else {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolRoot: missing required field 'uri'";
        return {};
    }
    if (const QJsonValue metaValue = obj.value("_meta"_L1); metaValue.isObject()) {
        text.setMeta(McpProtocolMeta::fromJson(metaValue.toObject()));
    }
    return text;
}

QJsonObject McpProtocolRoot::toJson(const McpProtocolRoot &text)
{
    QJsonObject obj;
    obj["uri"_L1] = text.uri();
    if (text.name().has_value()) {
        obj["name"_L1] = *text.name();
    }
    if (text.meta().has_value()) {
        obj["_meta"_L1] = McpProtocolMeta::toJson(*text.meta());
    }
    return obj;
}

std::optional<QString> McpProtocolRoot::name() const
{
    return mName;
}

void McpProtocolRoot::setName(std::optional<QString> newName)
{
    mName = std::move(newName);
}

QString McpProtocolRoot::uri() const
{
    return mUri;
}

void McpProtocolRoot::setUri(const QString &newUri)
{
    mUri = newUri;
}

std::optional<McpProtocolMeta> McpProtocolRoot::meta() const
{
    return mMeta;
}

void McpProtocolRoot::setMeta(std::optional<McpProtocolMeta> newMeta)
{
    mMeta = std::move(newMeta);
}
