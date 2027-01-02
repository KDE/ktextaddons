/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "mcpprotocolmodelpreferences.h"
#include <QDebug>
#include <QJsonArray>
#include <QJsonObject>

using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;
McpProtocolModelPreferences::McpProtocolModelPreferences() = default;

bool McpProtocolModelPreferences::operator==(const McpProtocolModelPreferences &other) const = default;

QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolModelPreferences &t)
{
    d.space() << "costPriority:" << t.costPriority();
    d.space() << "hints:" << t.hints();
    d.space() << "intelligencePriority:" << t.intelligencePriority();
    d.space() << "speedPriority:" << t.speedPriority();
    return d;
}

McpProtocolModelPreferences McpProtocolModelPreferences::fromJson(const QJsonObject &obj)
{
    McpProtocolModelPreferences result;
    if (const QJsonValue costPriorityValue = obj.value("costPriority"_L1); costPriorityValue.isDouble()) {
        result.setCostPriority(costPriorityValue.toDouble());
    }
    if (const QJsonValue hintsValue = obj.value("hints"_L1); hintsValue.isArray()) {
        const QJsonArray arr = hintsValue.toArray();
        QList<McpProtocolModelHint> hints;
        hints.reserve(arr.count());
        for (const auto &v : arr) {
            hints.append(McpProtocolModelHint::fromJson(v.toObject()));
        }
        result.setHints(std::move(hints));
    }
    if (const QJsonValue intelligencePriorityValue = obj.value("intelligencePriority"_L1); intelligencePriorityValue.isDouble()) {
        result.setIntelligencePriority(intelligencePriorityValue.toDouble());
    }
    if (const QJsonValue speedPriorityValue = obj.value("speedPriority"_L1); speedPriorityValue.isDouble()) {
        result.setSpeedPriority(speedPriorityValue.toDouble());
    }
    return result;
}

QJsonObject McpProtocolModelPreferences::toJson(const McpProtocolModelPreferences &preferences)
{
    QJsonObject obj;
    if (preferences.costPriority().has_value()) {
        obj["costPriority"_L1] = *preferences.costPriority();
    }
    if (preferences.hints().has_value()) {
        QJsonArray hints;
        const auto prefs = *preferences.hints();
        for (const auto &v : prefs) {
            hints.append(McpProtocolModelHint::toJson(v));
        }
        obj["hints"_L1] = hints;
    }
    if (preferences.intelligencePriority().has_value()) {
        obj["intelligencePriority"_L1] = *preferences.intelligencePriority();
    }
    if (preferences.speedPriority().has_value()) {
        obj["speedPriority"_L1] = *preferences.speedPriority();
    }
    return obj;
}

std::optional<double> McpProtocolModelPreferences::costPriority() const
{
    return mCostPriority;
}

void McpProtocolModelPreferences::setCostPriority(std::optional<double> newCostPriority)
{
    mCostPriority = newCostPriority;
}

std::optional<QList<McpProtocolModelHint>> McpProtocolModelPreferences::hints() const
{
    return mHints;
}

void McpProtocolModelPreferences::setHints(std::optional<QList<McpProtocolModelHint>> newHints)
{
    mHints = std::move(newHints);
}

std::optional<double> McpProtocolModelPreferences::intelligencePriority() const
{
    return mIntelligencePriority;
}

void McpProtocolModelPreferences::setIntelligencePriority(std::optional<double> newIntelligencePriority)
{
    mIntelligencePriority = newIntelligencePriority;
}

std::optional<double> McpProtocolModelPreferences::speedPriority() const
{
    return mSpeedPriority;
}

void McpProtocolModelPreferences::setSpeedPriority(std::optional<double> newSpeedPriority)
{
    mSpeedPriority = newSpeedPriority;
}
