/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "textautogenerateselectpromptwidget.h"
#include "core/models/textautogeneratetextpromptmodel.h"
#include "core/models/textautogeneratetextpromptsortfilterproxymodel.h"
#include "core/textautogenerateagentprompskillmanager.h"
#include "core/textautogeneratemanager.h"
#include "textautogenerateselectpromptlistwidget.h"
#include "widgets/promptswidget/textautogeneratesearchpromptwidget.h"
#include <QVBoxLayout>
using namespace TextAutoGenerateText;
using namespace Qt::Literals::StringLiterals;
TextAutoGenerateSelectPromptWidget::TextAutoGenerateSelectPromptWidget(TextAutoGenerateManager *manager, QWidget *parent)
    : QWidget{parent}
    , mListWidget(new TextAutoGenerateSelectPromptListWidget(this))
    , mPromptModel(new TextAutoGenerateTextPromptModel(this))
    , mManager(manager)
    , mSearchPromptWidget(new TextAutoGenerateSearchPromptWidget(this))
{
    auto mainLayout = new QVBoxLayout(this);
    mainLayout->setObjectName(u"mainLayout"_s);
    mainLayout->setContentsMargins({});

    mPromptModel->setObjectName(u"mPromptModel"_s);
    auto filterProxyModel = new TextAutoGenerateTextPromptSortFilterProxyModel(this);
    filterProxyModel->setSourceModel(mPromptModel);

    mSearchPromptWidget->setObjectName(u"mSearchPromptWidget"_s);
    mainLayout->addWidget(mSearchPromptWidget);
    // TODO connect to model

    mListWidget->setModel(filterProxyModel);
    mListWidget->setObjectName(u"mListWidget"_s);
    mainLayout->addWidget(mListWidget);

    connect(mListWidget, &TextAutoGenerateSelectPromptListWidget::addPrompt, this, &TextAutoGenerateSelectPromptWidget::slotAddPrompt);
    connect(mListWidget, &TextAutoGenerateSelectPromptListWidget::editPrompt, this, &TextAutoGenerateSelectPromptWidget::slotEditPrompt);
    connect(mListWidget, &TextAutoGenerateSelectPromptListWidget::removePrompt, this, &TextAutoGenerateSelectPromptWidget::slotRemovePrompt);
    load();
}

TextAutoGenerateSelectPromptWidget::~TextAutoGenerateSelectPromptWidget() = default;

void TextAutoGenerateSelectPromptWidget::slotEditPrompt(const TextAutoGenerateText::TextAutoGeneratePrompt &prompt)
{
    mPromptModel->updatePrompt(prompt);
    Q_EMIT settingsChanged();
}

void TextAutoGenerateSelectPromptWidget::slotAddPrompt(const TextAutoGenerateText::TextAutoGeneratePrompt &prompt)
{
    mPromptModel->addPrompt(prompt);
    Q_EMIT settingsChanged();
}

void TextAutoGenerateSelectPromptWidget::slotRemovePrompt(const QByteArray &identifier)
{
    mPromptModel->removePrompt(identifier);
    Q_EMIT settingsChanged();
}

QList<TextAutoGeneratePrompt> TextAutoGenerateSelectPromptWidget::prompts() const
{
    return mPromptModel->prompts();
}

void TextAutoGenerateSelectPromptWidget::load()
{
    if (mManager) {
        mPromptModel->setPrompt(mManager->textAutoGenerateAgentPrompSkillManager()->prompts());
    }
}

void TextAutoGenerateSelectPromptWidget::save()
{
    if (mManager) {
        mManager->textAutoGenerateAgentPrompSkillManager()->setPrompts(mPromptModel->prompts());
    }
}

#include "moc_textautogenerateselectpromptwidget.cpp"
