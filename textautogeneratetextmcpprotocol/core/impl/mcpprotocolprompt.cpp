/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "mcpprotocolprompt.h"
#include "textautogeneratetextmcpprotocol_core_debug.h"
#include <QDebug>
#include <QJsonArray>
#include <QJsonObject>

using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;
McpProtocolPrompt::McpProtocolPrompt() = default;

bool McpProtocolPrompt::operator==(const McpProtocolPrompt &other) const = default;

bool McpProtocolPrompt::isValid() const
{
    return !mName.isEmpty();
}

QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolPrompt &t)
{
    d.space() << "meta:" << t.meta();
    d.space() << "arguments:" << t.arguments();
    d.space() << "description:" << t.description();
    d.space() << "icons:" << t.icons();
    d.space() << "name:" << t.name();
    d.space() << "title:" << t.title();
    return d;
}

McpProtocolPrompt McpProtocolPrompt::fromJson(const QJsonObject &obj)
{
    McpProtocolPrompt prompt;

    if (const QJsonValue metaValue = obj.value("_meta"_L1); metaValue.isObject()) {
        prompt.setMeta(McpProtocolMeta::fromJson(metaValue.toObject()));
    }
    if (const QJsonValue argumentsValue = obj.value("arguments"_L1); argumentsValue.isArray()) {
        const QJsonArray arr = argumentsValue.toArray();
        QList<McpProtocolPromptArgument> list_arguments;
        list_arguments.reserve(arr.count());
        for (const auto &v : arr) {
            // Skip arguments rejected by McpProtocolPromptArgument::fromJson
            if (McpProtocolPromptArgument argument = McpProtocolPromptArgument::fromJson(v.toObject()); argument.isValid()) {
                list_arguments.append(std::move(argument));
            }
        }
        prompt.setArguments(std::move(list_arguments));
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
    if (const QJsonValue nameValue = obj.value("name"_L1); nameValue.isString() && !nameValue.toString().isEmpty()) {
        prompt.setName(nameValue.toString());
    } else {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolPrompt: missing required field 'name'";
        return {};
    }
    if (obj.contains("title"_L1)) {
        prompt.setTitle(obj.value("title"_L1).toString());
    }
    return prompt;
}

QJsonObject McpProtocolPrompt::toJson(const McpProtocolPrompt &prompt)
{
    QJsonObject obj;
    obj["name"_L1] = prompt.name();
    if (prompt.meta().has_value()) {
        obj["_meta"_L1] = McpProtocolMeta::toJson(*prompt.meta());
    }
    if (prompt.arguments().has_value()) {
        const auto arguments = *prompt.arguments();
        QJsonArray arr_arguments;
        for (const auto &v : arguments) {
            arr_arguments.append(McpProtocolPromptArgument::toJson(v));
        }
        obj["arguments"_L1] = arr_arguments;
    }
    if (prompt.description().has_value()) {
        obj["description"_L1] = *prompt.description();
    }
    if (prompt.icons().has_value()) {
        QJsonArray arr_icons;
        const auto icons = *prompt.icons();
        for (const auto &v : icons) {
            arr_icons.append(McpProtocolIcon::toJson(v));
        }
        obj["icons"_L1] = arr_icons;
    }
    if (prompt.title().has_value()) {
        obj["title"_L1] = *prompt.title();
    }

    return obj;
}

std::optional<McpProtocolMeta> McpProtocolPrompt::meta() const
{
    return mMeta;
}

void McpProtocolPrompt::setMeta(std::optional<McpProtocolMeta> newMeta)
{
    mMeta = std::move(newMeta);
}

std::optional<QList<McpProtocolPromptArgument>> McpProtocolPrompt::arguments() const
{
    return mArguments;
}

void McpProtocolPrompt::setArguments(std::optional<QList<McpProtocolPromptArgument>> newArguments)
{
    mArguments = std::move(newArguments);
}

std::optional<QString> McpProtocolPrompt::description() const
{
    return mDescription;
}

void McpProtocolPrompt::setDescription(std::optional<QString> newDescription)
{
    mDescription = std::move(newDescription);
}

std::optional<QList<McpProtocolIcon>> McpProtocolPrompt::icons() const
{
    return mIcons;
}

void McpProtocolPrompt::setIcons(std::optional<QList<McpProtocolIcon>> newIcons)
{
    mIcons = std::move(newIcons);
}

QString McpProtocolPrompt::name() const
{
    return mName;
}

void McpProtocolPrompt::setName(const QString &newName)
{
    mName = newName;
}

std::optional<QString> McpProtocolPrompt::title() const
{
    return mTitle;
}

void McpProtocolPrompt::setTitle(std::optional<QString> newTitle)
{
    mTitle = std::move(newTitle);
}
