/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once
#include "core/prompts/textautogenerateprompt.h"
#include "textautogeneratetext_private_export.h"
#include <QWidget>
class KIconButton;
class QLineEdit;
class QPlainTextEdit;
namespace TextAutoGenerateText
{
class TextAutoGeneratePromptCategoryComboBox;
class TEXTAUTOGENERATETEXT_TESTS_EXPORT TextAutoGeneratePromptWidget : public QWidget
{
    Q_OBJECT
public:
    explicit TextAutoGeneratePromptWidget(QWidget *parent = nullptr);
    ~TextAutoGeneratePromptWidget() override;

    void setPrompt(const TextAutoGenerateText::TextAutoGeneratePrompt &prompt);
    [[nodiscard]] TextAutoGenerateText::TextAutoGeneratePrompt prompt() const;

Q_SIGNALS:
    void enableOkButton(bool enabled);

private:
    TEXTAUTOGENERATETEXT_NO_EXPORT void slotNameChanged(const QString &name);
    TextAutoGenerateText::TextAutoGeneratePrompt mCurrentPrompt;
    QLineEdit *const mName;
    KIconButton *const mIconName;
    QLineEdit *const mCommandCompletion;
    QPlainTextEdit *const mDescription;
    QPlainTextEdit *const mPrompt;
    TextAutoGeneratePromptCategoryComboBox *const mCategory;
};
}
