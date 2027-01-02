/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once
#include "core/prompts/textautogenerateskill.h"
#include "textautogeneratetext_private_export.h"
#include <QWidget>
class KIconButton;
class QLineEdit;
class QPlainTextEdit;
namespace TextAutoGenerateText
{
class TEXTAUTOGENERATETEXT_TESTS_EXPORT TextAutoGenerateSkillWidget : public QWidget
{
    Q_OBJECT
public:
    explicit TextAutoGenerateSkillWidget(QWidget *parent = nullptr);
    ~TextAutoGenerateSkillWidget() override;

    void setSkill(const TextAutoGenerateText::TextAutoGenerateSkill &skill);
    [[nodiscard]] TextAutoGenerateText::TextAutoGenerateSkill skill() const;

Q_SIGNALS:
    void enableOkButton(bool enabled);

private:
    TEXTAUTOGENERATETEXT_NO_EXPORT void slotNameChanged(const QString &name);
    TextAutoGenerateText::TextAutoGenerateSkill mCurrentSkill;
    QLineEdit *const mName;
    KIconButton *const mIconName;
    QLineEdit *const mDescription;
    QPlainTextEdit *const mInstructions;
};
}
