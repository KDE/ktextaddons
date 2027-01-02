/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "mcpprotocoltoolchoice.h"
#include "textautogeneratetextmcpprotocol_core_debug.h"
#include <QDebug>
#include <QJsonObject>

using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;
McpProtocolToolChoice::McpProtocolToolChoice() = default;

bool McpProtocolToolChoice::operator==(const McpProtocolToolChoice &other) const = default;

QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolToolChoice &t)
{
    d.space() << "mode:" << t.mode();
    return d;
}

McpProtocolToolChoice McpProtocolToolChoice::fromJson(const QJsonObject &obj)
{
    McpProtocolToolChoice result;
    if (const QJsonValue modeValue = obj.value("mode"_L1); modeValue.isString()) {
        result.setMode(convertModeFromString(modeValue.toString()));
    }
    return result;
}

QJsonObject McpProtocolToolChoice::toJson(const McpProtocolToolChoice &toolChoice)
{
    QJsonObject obj;
    if (toolChoice.mode() != McpProtocolToolChoice::Mode::Unknown) {
        obj["mode"_L1] = convertModeToString(toolChoice.mode());
    }
    return obj;
}

McpProtocolToolChoice::Mode McpProtocolToolChoice::mode() const
{
    return mMode;
}

void McpProtocolToolChoice::setMode(Mode newMode)
{
    mMode = newMode;
}

QString McpProtocolToolChoice::convertModeToString(McpProtocolToolChoice::Mode mode)
{
    switch (mode) {
    case Mode::Auto:
        return u"auto"_s;
    case Mode::None:
        return u"none"_s;
    case Mode::Required:
        return u"required"_s;
    case Mode::Unknown:
        return {};
    }
    return {};
}

McpProtocolToolChoice::Mode McpProtocolToolChoice::convertModeFromString(const QString &str)
{
    if (str == "auto"_L1) {
        return McpProtocolToolChoice::Mode::Auto;
    }
    if (str == "none"_L1) {
        return McpProtocolToolChoice::Mode::None;
    }
    if (str == "required"_L1) {
        return McpProtocolToolChoice::Mode::Required;
    }
    qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Invalid ToolChoice::Mode value: " << str;
    return McpProtocolToolChoice::Mode::Unknown;
}

#include "moc_mcpprotocoltoolchoice.cpp"
