/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "textautogeneratetextthinkinglevelcombobox.h"
#include <KLocalizedString>

using namespace TextAutoGenerateText;
TextAutoGenerateTextThinkingLevelComboBox::TextAutoGenerateTextThinkingLevelComboBox(QWidget *parent)
    : QComboBox(parent)
{
    setToolTip(
        i18nc("@info:tooltip",
              "How much the model reasons before answering. A higher level gives better answers to complex questions, but is slower and uses more tokens."));
}

TextAutoGenerateTextThinkingLevelComboBox::~TextAutoGenerateTextThinkingLevelComboBox() = default;

void TextAutoGenerateTextThinkingLevelComboBox::setThinkingLevels(const QList<std::pair<QString, QString>> &levels)
{
    clear();
    for (const auto &[value, label] : levels) {
        addItem(label, value);
    }
    const bool visible = !levels.isEmpty();
    setVisible(visible);
}

void TextAutoGenerateTextThinkingLevelComboBox::setThinkingLevel(const QString &level)
{
    setCurrentIndex(std::max(0, findData(level)));
}

QString TextAutoGenerateTextThinkingLevelComboBox::thinkingLevel() const
{
    return currentData().toString();
}

#include "moc_textautogeneratetextthinkinglevelcombobox.cpp"
