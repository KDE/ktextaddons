/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "textautogenerateskillwidget.h"
#include <KIconButton>
#include <KLineEditEventHandler>
#include <KLocalizedString>
#include <QFormLayout>
#include <QLineEdit>
#include <QPlainTextEdit>
using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateText;

TextAutoGenerateSkillWidget::TextAutoGenerateSkillWidget(QWidget *parent)
    : QWidget{parent}
    , mName(new QLineEdit(this))
    , mIconName(new KIconButton(this))
    , mDescription(new QLineEdit(this))
    , mInstructions(new QPlainTextEdit(this))
{
    auto mainLayout = new QFormLayout(this);
    mainLayout->setObjectName(u"mainLayout"_s);
    mainLayout->setContentsMargins({});

    mName->setObjectName(u"mName"_s);
    KLineEditEventHandler::catchReturnKey(mName);
    connect(mName, &QLineEdit::textChanged, this, &TextAutoGenerateSkillWidget::slotNameChanged);

    mIconName->setObjectName(u"mIconName"_s);
    mDescription->setObjectName(u"mDescription"_s);
    KLineEditEventHandler::catchReturnKey(mDescription);
    mInstructions->setObjectName(u"mInstructions"_s);

    mainLayout->addRow(i18n("Name:"), mName);
    mainLayout->addRow(i18n("Icon:"), mIconName);
    mainLayout->addRow(i18n("Description:"), mDescription);
    mainLayout->addRow(i18n("Instructions:"), mInstructions);
}

TextAutoGenerateSkillWidget::~TextAutoGenerateSkillWidget() = default;

void TextAutoGenerateSkillWidget::slotNameChanged(const QString &name)
{
    Q_EMIT enableOkButton(!name.trimmed().isEmpty());
}

void TextAutoGenerateSkillWidget::setSkill(const TextAutoGenerateText::TextAutoGenerateSkill &skill)
{
    mCurrentSkill = skill;
    mName->setText(skill.name());
    mIconName->setIcon(skill.iconName());
    mDescription->setText(skill.description());
    mInstructions->setPlainText(skill.instructions());
}

TextAutoGenerateText::TextAutoGenerateSkill TextAutoGenerateSkillWidget::skill() const
{
    TextAutoGenerateText::TextAutoGenerateSkill skill = mCurrentSkill;
    if (!skill.isValid()) {
        skill.createUniqueIdentifier();
    }
    skill.setDescription(mDescription->text());
    skill.setInstructions(mInstructions->toPlainText());
    skill.setName(mName->text());
    skill.setIconName(mIconName->icon());
    return skill;
}

#include "moc_textautogenerateskillwidget.cpp"
