/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once
#include "textautogeneratetextmcpprotocolcore_export.h"
#include <QList>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolModelHint>
#include <optional>
class QJsonObject;
class QDebug;
namespace TextAutoGenerateTextMcpProtocolCore
{
/*!
 * \class TextAutoGenerateTextMcpProtocolCore::McpProtocolModelPreferences
 * \inmodule TextAutoGenerateTextMcpProtocolCore
 * \inheaderfile TextAutoGenerateTextMcpProtocolCore/McpProtocolModelPreferences
 */
class TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT McpProtocolModelPreferences
{
public:
    /*!
     */
    McpProtocolModelPreferences();

    /*!
     */
    [[nodiscard]] bool operator==(const McpProtocolModelPreferences &other) const;

    /*!
     */
    [[nodiscard]] static McpProtocolModelPreferences fromJson(const QJsonObject &obj);
    /*!
     */
    [[nodiscard]] static QJsonObject toJson(const McpProtocolModelPreferences &preferences);

    /*!
     */
    [[nodiscard]] std::optional<double> costPriority() const;
    /*!
     */
    void setCostPriority(std::optional<double> newCostPriority);

    /*!
     */
    [[nodiscard]] std::optional<QList<McpProtocolModelHint>> hints() const;
    /*!
     */
    void setHints(std::optional<QList<McpProtocolModelHint>> newHints);

    /*!
     */
    [[nodiscard]] std::optional<double> intelligencePriority() const;
    /*!
     */
    void setIntelligencePriority(std::optional<double> newIntelligencePriority);

    /*!
     */
    [[nodiscard]] std::optional<double> speedPriority() const;
    /*!
     */
    void setSpeedPriority(std::optional<double> newSpeedPriority);

private:
    std::optional<double> mCostPriority;
    std::optional<QList<McpProtocolModelHint>> mHints;
    std::optional<double> mIntelligencePriority;
    std::optional<double> mSpeedPriority;
};
}
Q_DECLARE_TYPEINFO(TextAutoGenerateTextMcpProtocolCore::McpProtocolModelPreferences, Q_RELOCATABLE_TYPE);
TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolModelPreferences &t);
