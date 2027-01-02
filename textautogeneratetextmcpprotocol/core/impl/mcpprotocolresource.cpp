/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "mcpprotocolresource.h"
#include "textautogeneratetextmcpprotocol_core_debug.h"
#include <QJsonArray>
#include <QJsonObject>

using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;
McpProtocolResource::McpProtocolResource() = default;

bool McpProtocolResource::operator==(const McpProtocolResource &other) const = default;

bool McpProtocolResource::isValid() const
{
    return !mName.isEmpty() && !mUri.isEmpty();
}

QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolResource &t)
{
    d.space() << "uri:" << t.uri();
    d.space() << "title:" << t.title();
    d.space() << "size:" << t.size();
    d.space() << "name:" << t.name();
    d.space() << "mimeType:" << t.mimeType();
    d.space() << "icons:" << t.icons();
    d.space() << "description:" << t.description();
    d.space() << "annotations:" << t.annotations();
    d.space() << "meta:" << t.meta();
    return d;
}

McpProtocolResource McpProtocolResource::fromJson(const QJsonObject &obj)
{
    McpProtocolResource prompt;
    if (const QJsonValue metaValue = obj.value("_meta"_L1); metaValue.isObject()) {
        prompt.setMeta(McpProtocolMeta::fromJson(metaValue.toObject()));
    }
    if (const QJsonValue annotationsValue = obj.value("annotations"_L1); annotationsValue.isObject()) {
        prompt.setAnnotations(McpProtocolAnnotations::fromJson(annotationsValue.toObject()));
    }
    if (obj.contains("description"_L1)) {
        prompt.setDescription(obj.value("description"_L1).toString());
    }
    if (const QJsonValue iconsValue = obj.value("icons"_L1); iconsValue.isArray()) {
        const QJsonArray arr = iconsValue.toArray();
        QList<McpProtocolIcon> list_icons;
        list_icons.reserve(arr.count());
        for (const auto &v : arr) {
            // Skip icons rejected by McpProtocolIcon::fromJson
            if (McpProtocolIcon icon = McpProtocolIcon::fromJson(v.toObject()); icon.isValid()) {
                list_icons.append(std::move(icon));
            }
        }
        prompt.setIcons(std::move(list_icons));
    }
    if (obj.contains("mimeType"_L1)) {
        prompt.setMimeType(obj.value("mimeType"_L1).toString());
    }
    if (const QJsonValue nameValue = obj.value("name"_L1); nameValue.isString() && !nameValue.toString().isEmpty()) {
        prompt.setName(nameValue.toString());
    } else {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolResource: missing required field 'name'";
        return {};
    }
    if (const QJsonValue sizeValue = obj.value("size"_L1); sizeValue.isDouble()) {
        prompt.setSize(sizeValue.toInteger());
    }
    if (obj.contains("title"_L1)) {
        prompt.setTitle(obj.value("title"_L1).toString());
    }
    if (const QJsonValue uriValue = obj.value("uri"_L1); uriValue.isString() && !uriValue.toString().isEmpty()) {
        prompt.setUri(uriValue.toString());
    } else {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolResource: missing required field 'uri'";
        return {};
    }

    return prompt;
}

QJsonObject McpProtocolResource::toJson(const McpProtocolResource &resource)
{
    QJsonObject obj;
    obj["name"_L1] = resource.name();
    obj["uri"_L1] = resource.uri();
    if (resource.meta().has_value()) {
        obj["_meta"_L1] = McpProtocolMeta::toJson(*resource.meta());
    }
    if (resource.annotations().has_value()) {
        obj.insert("annotations"_L1, McpProtocolAnnotations::toJson(*resource.annotations()));
    }
    if (resource.description().has_value()) {
        obj.insert("description"_L1, *resource.description());
    }
    if (resource.icons().has_value()) {
        QJsonArray arr_icons;
        const auto icons = *resource.icons();
        for (const auto &v : icons) {
            arr_icons.append(McpProtocolIcon::toJson(v));
        }
        obj.insert("icons"_L1, arr_icons);
    }
    if (resource.mimeType().has_value()) {
        obj.insert("mimeType"_L1, *resource.mimeType());
    }
    if (resource.size().has_value()) {
        obj.insert("size"_L1, *resource.size());
    }
    if (resource.title().has_value()) {
        obj.insert("title"_L1, *resource.title());
    }
    return obj;
}

QString McpProtocolResource::uri() const
{
    return mUri;
}

void McpProtocolResource::setUri(const QString &newUri)
{
    mUri = newUri;
}

std::optional<QString> McpProtocolResource::title() const
{
    return mTitle;
}

void McpProtocolResource::setTitle(std::optional<QString> newTitle)
{
    mTitle = std::move(newTitle);
}

std::optional<qint64> McpProtocolResource::size() const
{
    return mSize;
}

void McpProtocolResource::setSize(std::optional<qint64> newSize)
{
    mSize = newSize;
}

QString McpProtocolResource::name() const
{
    return mName;
}

void McpProtocolResource::setName(const QString &newName)
{
    mName = newName;
}

std::optional<QString> McpProtocolResource::mimeType() const
{
    return mMimeType;
}

void McpProtocolResource::setMimeType(std::optional<QString> newMimeType)
{
    mMimeType = std::move(newMimeType);
}

std::optional<QList<McpProtocolIcon>> McpProtocolResource::icons() const
{
    return mIcons;
}

void McpProtocolResource::setIcons(std::optional<QList<McpProtocolIcon>> newIcons)
{
    mIcons = std::move(newIcons);
}

std::optional<QString> McpProtocolResource::description() const
{
    return mDescription;
}

void McpProtocolResource::setDescription(std::optional<QString> newDescription)
{
    mDescription = std::move(newDescription);
}

std::optional<McpProtocolAnnotations> McpProtocolResource::annotations() const
{
    return mAnnotations;
}

void McpProtocolResource::setAnnotations(std::optional<McpProtocolAnnotations> newAnnotations)
{
    mAnnotations = std::move(newAnnotations);
}

std::optional<McpProtocolMeta> McpProtocolResource::meta() const
{
    return mMeta;
}

void McpProtocolResource::setMeta(std::optional<McpProtocolMeta> newMeta)
{
    mMeta = std::move(newMeta);
}
