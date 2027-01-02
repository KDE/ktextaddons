/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "mcpprotocolimplementation.h"
#include "textautogeneratetextmcpprotocol_core_debug.h"
#include <QDebug>
#include <QJsonArray>
#include <QJsonObject>
#include <utility>
using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;
McpProtocolImplementation::McpProtocolImplementation() = default;

bool McpProtocolImplementation::operator==(const McpProtocolImplementation &other) const = default;

QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolImplementation &t)
{
    d.space() << "version:" << t.version();
    d.space() << "name:" << t.name();
    d.space() << "title:" << t.title();
    d.space() << "description:" << t.description();
    d.space() << "icons:" << t.icons();
    d.space() << "websiteUrl:" << t.websiteUrl();
    return d;
}

bool McpProtocolImplementation::isValid() const
{
    // Empty version is allowed: only check that fields were set (fromJson() returns a default object on error)
    return !mName.isEmpty() && !mVersion.isNull();
}

McpProtocolImplementation McpProtocolImplementation::fromJson(const QJsonObject &obj)
{
    McpProtocolImplementation impl;
    if (const QJsonValue nameValue = obj.value("name"_L1); nameValue.isString()) {
        impl.setName(nameValue.toString());
    } else {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolImplementation: missing required field 'name'";
        return {};
    }
    if (const QJsonValue versionValue = obj.value("version"_L1); versionValue.isString()) {
        impl.setVersion(versionValue.toString());
    } else {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolImplementation: missing required field 'version'";
        return {};
    }
    if (obj.contains("description"_L1)) {
        impl.setDescription(obj.value("description"_L1).toString());
    }
    if (const QJsonValue iconsValue = obj.value("icons"_L1); iconsValue.isArray()) {
        const QJsonArray arr = iconsValue.toArray();
        QList<McpProtocolIcon> icons;
        icons.reserve(arr.count());
        for (const auto &v : arr) {
            McpProtocolIcon icon = McpProtocolIcon::fromJson(v.toObject());
            if (icon.isValid()) {
                icons.append(std::move(icon));
            }
        }
        impl.setIcons(std::move(icons));
    }
    if (obj.contains("title"_L1)) {
        impl.setTitle(obj.value("title"_L1).toString());
    }
    if (obj.contains("websiteUrl"_L1)) {
        impl.setWebsiteUrl(obj.value("websiteUrl"_L1).toString());
    }
    return impl;
}

QJsonObject McpProtocolImplementation::toJson(const McpProtocolImplementation &impl)
{
    QJsonObject obj;
    obj["name"_L1] = impl.name();
    obj["version"_L1] = impl.version();
    if (impl.description().has_value()) {
        obj["description"_L1] = *impl.description();
    }
    if (impl.icons().has_value()) {
        QJsonArray arr_icons;
        const auto icons = *impl.icons();
        for (const auto &v : icons) {
            arr_icons.append(McpProtocolIcon::toJson(v));
        }
        obj["icons"_L1] = arr_icons;
    }
    if (impl.title().has_value()) {
        obj["title"_L1] = *impl.title();
    }
    if (impl.websiteUrl().has_value()) {
        obj["websiteUrl"_L1] = *impl.websiteUrl();
    }
    return obj;
}

std::optional<QString> McpProtocolImplementation::description() const
{
    return mDescription;
}

void McpProtocolImplementation::setDescription(std::optional<QString> newDescription)
{
    mDescription = std::move(newDescription);
}

std::optional<QList<McpProtocolIcon>> McpProtocolImplementation::icons() const
{
    return mIcons;
}

void McpProtocolImplementation::setIcons(std::optional<QList<McpProtocolIcon>> newIcons)
{
    mIcons = std::move(newIcons);
}

QString McpProtocolImplementation::name() const
{
    return mName;
}

void McpProtocolImplementation::setName(const QString &newName)
{
    mName = newName;
}

std::optional<QString> McpProtocolImplementation::title() const
{
    return mTitle;
}

void McpProtocolImplementation::setTitle(std::optional<QString> newTitle)
{
    mTitle = std::move(newTitle);
}

QString McpProtocolImplementation::version() const
{
    return mVersion;
}

void McpProtocolImplementation::setVersion(const QString &newVersion)
{
    mVersion = newVersion;
}

std::optional<QString> McpProtocolImplementation::websiteUrl() const
{
    return mWebsiteUrl;
}

void McpProtocolImplementation::setWebsiteUrl(std::optional<QString> newWebsiteUrl)
{
    mWebsiteUrl = std::move(newWebsiteUrl);
}
