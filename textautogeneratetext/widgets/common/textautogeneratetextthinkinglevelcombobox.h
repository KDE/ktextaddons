/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "textautogeneratetext_private_export.h"
#include <QComboBox>
namespace TextAutoGenerateText
{
class TEXTAUTOGENERATETEXT_TESTS_EXPORT TextAutoGenerateTextThinkingLevelComboBox : public QComboBox
{
    Q_OBJECT
public:
    explicit TextAutoGenerateTextThinkingLevelComboBox(QWidget *parent = nullptr);
    ~TextAutoGenerateTextThinkingLevelComboBox() override;

    void setThinkingLevels(const QList<std::pair<QString, QString>> &levels);
    void setThinkingLevel(const QString &level);

    [[nodiscard]] QString thinkingLevel() const;
};
}
