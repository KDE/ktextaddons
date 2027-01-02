/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "mcpprotocolpromptreference.h"
#include "textautogeneratetextmcpprotocol_core_debug.h"
#include <QDebug>
#include <QJsonObject>

using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;
McpProtocolPromptReference::McpProtocolPromptReference() = default;

QByteArray McpProtocolPromptReference::type()
{
    return "ref/prompt"_ba;
}

bool McpProtocolPromptReference::operator==(const McpProtocolPromptReference &other) const = default;

bool McpProtocolPromptReference::isValid() const
{
    return !mName.isEmpty();
}

QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolPromptReference &t)
{
    d.space() << "name:" << t.name();
    d.space() << "title:" << t.title();
    return d;
}

McpProtocolPromptReference McpProtocolPromptReference::fromJson(const QJsonObject &obj)
{
    McpProtocolPromptReference prompt;
    if (const QJsonValue nameValue = obj.value("name"_L1); nameValue.isString() && !nameValue.toString().isEmpty()) {
        prompt.setName(nameValue.toString());
    } else {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolPromptReference: missing required field 'name'";
        return {};
    }
    if (obj.contains("title"_L1)) {
        prompt.setTitle(obj.value("title"_L1).toString());
    }
    if (obj.value("type"_L1).toString() != QString::fromLatin1(McpProtocolPromptReference::type())) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG)
            << "Field 'type' must be" << McpProtocolPromptReference::type() << ", got:" << obj.value("type"_L1).toString();
        return {};
    }
    return prompt;
}

QJsonObject McpProtocolPromptReference::toJson(const McpProtocolPromptReference &promptReference)
{
    QJsonObject obj;
    obj["name"_L1] = promptReference.name();
    obj["type"_L1] = QString::fromLatin1(McpProtocolPromptReference::type());
    if (promptReference.title().has_value()) {
        obj.insert("title"_L1, *promptReference.title());
    }
    return obj;
}

QString McpProtocolPromptReference::name() const
{
    return mName;
}

void McpProtocolPromptReference::setName(const QString &newName)
{
    mName = newName;
}

std::optional<QString> McpProtocolPromptReference::title() const
{
    return mTitle;
}

void McpProtocolPromptReference::setTitle(std::optional<QString> newTitle)
{
    mTitle = std::move(newTitle);
}
