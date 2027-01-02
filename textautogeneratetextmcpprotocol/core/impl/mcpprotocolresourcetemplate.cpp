/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "mcpprotocolresourcetemplate.h"
#include "textautogeneratetextmcpprotocol_core_debug.h"
#include <QDebug>
#include <QJsonArray>
#include <QJsonObject>
using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;
McpProtocolResourceTemplate::McpProtocolResourceTemplate() = default;

bool McpProtocolResourceTemplate::operator==(const McpProtocolResourceTemplate &other) const = default;

bool McpProtocolResourceTemplate::isValid() const
{
    return !mName.isEmpty() && !mUriTemplate.isEmpty();
}

QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolResourceTemplate &t)
{
    d.space() << "meta:" << t.meta();
    d.space() << "annotations:" << t.annotations();
    d.space() << "description:" << t.description();
    d.space() << "mimeType:" << t.mimeType();
    d.space() << "icons:" << t.icons();
    d.space() << "name:" << t.name();
    d.space() << "title:" << t.title();
    d.space() << "uriTemplate:" << t.uriTemplate();
    return d;
}

McpProtocolResourceTemplate McpProtocolResourceTemplate::fromJson(const QJsonObject &obj)
{
    McpProtocolResourceTemplate prompt;
    if (const QJsonValue metaValue = obj.value("_meta"_L1); metaValue.isObject()) {
        prompt.setMeta(McpProtocolMeta::fromJson(metaValue.toObject()));
    }
    if (const QJsonValue annotationsValue = obj.value("annotations"_L1); annotationsValue.isObject()) {
        prompt.setAnnotations(McpProtocolAnnotations::fromJson(annotationsValue.toObject()));
    }
    if (obj.contains("description"_L1)) {
        prompt.setDescription(obj.value("description"_L1).toString());
    }
    if (obj.contains("mimeType"_L1)) {
        prompt.setMimeType(obj.value("mimeType"_L1).toString());
    }
    if (const QJsonValue nameValue = obj.value("name"_L1); nameValue.isString() && !nameValue.toString().isEmpty()) {
        prompt.setName(nameValue.toString());
    } else {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolResourceTemplate: missing required field 'name'";
        return {};
    }
    if (obj.contains("title"_L1)) {
        prompt.setTitle(obj.value("title"_L1).toString());
    }
    if (const QJsonValue uriTemplateValue = obj.value("uriTemplate"_L1); uriTemplateValue.isString() && !uriTemplateValue.toString().isEmpty()) {
        prompt.setUriTemplate(uriTemplateValue.toString());
    } else {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolResourceTemplate: missing required field 'uriTemplate'";
        return {};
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
    return prompt;
}

QJsonObject McpProtocolResourceTemplate::toJson(const McpProtocolResourceTemplate &resourceTemplate)
{
    QJsonObject obj;
    obj["name"_L1] = resourceTemplate.name();
    obj["uriTemplate"_L1] = resourceTemplate.uriTemplate();
    if (resourceTemplate.meta().has_value()) {
        obj.insert("_meta"_L1, McpProtocolMeta::toJson(*resourceTemplate.meta()));
    }
    if (resourceTemplate.annotations().has_value()) {
        obj.insert("annotations"_L1, McpProtocolAnnotations::toJson(*resourceTemplate.annotations()));
    }
    if (resourceTemplate.description().has_value()) {
        obj.insert("description"_L1, *resourceTemplate.description());
    }
    if (resourceTemplate.icons().has_value()) {
        QJsonArray arr_icons;
        const auto icons = *resourceTemplate.icons();
        for (const auto &v : icons) {
            arr_icons.append(McpProtocolIcon::toJson(v));
        }
        obj.insert("icons"_L1, arr_icons);
    }
    if (resourceTemplate.mimeType().has_value()) {
        obj.insert("mimeType"_L1, *resourceTemplate.mimeType());
    }
    if (resourceTemplate.title().has_value()) {
        obj.insert("title"_L1, *resourceTemplate.title());
    }
    return obj;
}

std::optional<McpProtocolMeta> McpProtocolResourceTemplate::meta() const
{
    return mMeta;
}

void McpProtocolResourceTemplate::setMeta(std::optional<McpProtocolMeta> newMeta)
{
    mMeta = std::move(newMeta);
}

std::optional<McpProtocolAnnotations> McpProtocolResourceTemplate::annotations() const
{
    return mAnnotations;
}

void McpProtocolResourceTemplate::setAnnotations(std::optional<McpProtocolAnnotations> newAnnotations)
{
    mAnnotations = std::move(newAnnotations);
}

std::optional<QString> McpProtocolResourceTemplate::description() const
{
    return mDescription;
}

void McpProtocolResourceTemplate::setDescription(std::optional<QString> newDescription)
{
    mDescription = std::move(newDescription);
}

std::optional<QList<McpProtocolIcon>> McpProtocolResourceTemplate::icons() const
{
    return mIcons;
}

void McpProtocolResourceTemplate::setIcons(std::optional<QList<McpProtocolIcon>> newIcons)
{
    mIcons = std::move(newIcons);
}

std::optional<QString> McpProtocolResourceTemplate::mimeType() const
{
    return mMimeType;
}

void McpProtocolResourceTemplate::setMimeType(std::optional<QString> newMimeType)
{
    mMimeType = std::move(newMimeType);
}

QString McpProtocolResourceTemplate::name() const
{
    return mName;
}

void McpProtocolResourceTemplate::setName(const QString &newName)
{
    mName = newName;
}

std::optional<QString> McpProtocolResourceTemplate::title() const
{
    return mTitle;
}

void McpProtocolResourceTemplate::setTitle(std::optional<QString> newTitle)
{
    mTitle = std::move(newTitle);
}

QString McpProtocolResourceTemplate::uriTemplate() const
{
    return mUriTemplate;
}

void McpProtocolResourceTemplate::setUriTemplate(const QString &newUriTemplate)
{
    mUriTemplate = newUriTemplate;
}
