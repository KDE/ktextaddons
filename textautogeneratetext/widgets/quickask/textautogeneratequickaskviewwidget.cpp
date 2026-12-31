/*
  SPDX-FileCopyrightText: 2025-2026 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "textautogeneratequickaskviewwidget.h"

#include "widgets/common/textautogenerateresultwidget.h"
#include "widgets/common/textautogeneratetextlineeditwidget.h"
#include "widgets/common/textautogeneratetoolshowmetadatadialog.h"
#include "widgets/instancesmanager/textautogeneratetextinstancesmanagerdialog.h"
#include "widgets/quickask/textautogeneratequickaskheaderwidget.h"
#include <QVBoxLayout>
#include <TextAutoGenerateText/TextAutoGenerateManager>
using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateText;
TextAutoGenerateQuickAskViewWidget::TextAutoGenerateQuickAskViewWidget(TextAutoGenerateText::TextAutoGenerateManager *manager, QWidget *parent)
    : QWidget{parent}
    , mTextAutoGenerateTextLineWidget(new TextAutoGenerateTextLineEditWidget(manager, this))
    , mTextAutoGenerateResultWidget(new TextAutoGenerateResultWidget(manager, this))
    , mTextAutoGenerateQuickAskHeaderWidget(new TextAutoGenerateQuickAskHeaderWidget(manager, this))
    , mManager(manager)
{
    auto mainLayout = new QVBoxLayout(this);
    mainLayout->setObjectName(u"mainLayout"_s);
    mainLayout->setContentsMargins({});
    mainLayout->setSpacing(0);

    mTextAutoGenerateQuickAskHeaderWidget->setObjectName(u"mTextAutoGenerateQuickAskHeaderWidget"_s);
    mainLayout->addWidget(mTextAutoGenerateQuickAskHeaderWidget);

    mTextAutoGenerateResultWidget->setObjectName(u"mTextAutoGenerateResultWidget"_s);
    mainLayout->addWidget(mTextAutoGenerateResultWidget, 1);

    mTextAutoGenerateTextLineWidget->setObjectName(u"mTextAutoGenerateTextLineWidget"_s);
    mainLayout->addWidget(mTextAutoGenerateTextLineWidget);
    connect(mTextAutoGenerateTextLineWidget, &TextAutoGenerateTextLineEditWidget::editingFinished, this, &TextAutoGenerateQuickAskViewWidget::editingFinished);
    connect(mTextAutoGenerateQuickAskHeaderWidget,
            &TextAutoGenerateQuickAskHeaderWidget::configureRequested,
            this,
            &TextAutoGenerateQuickAskViewWidget::slotConfigureInstances);

    connect(mTextAutoGenerateQuickAskHeaderWidget,
            &TextAutoGenerateQuickAskHeaderWidget::showInternalToolsMetaData,
            this,
            &TextAutoGenerateQuickAskViewWidget::slotShowInternalToolsMetaData);

    connect(mTextAutoGenerateResultWidget, &TextAutoGenerateResultWidget::cancelRequested, this, &TextAutoGenerateQuickAskViewWidget::cancelRequested);
    connect(mTextAutoGenerateResultWidget,
            &TextAutoGenerateResultWidget::editMessageRequested,
            this,
            &TextAutoGenerateQuickAskViewWidget::editMessageRequested);
    connect(mTextAutoGenerateResultWidget,
            &TextAutoGenerateResultWidget::refreshAnswerRequested,
            this,
            &TextAutoGenerateQuickAskViewWidget::refreshAnswerRequested);
    connect(mTextAutoGenerateResultWidget,
            &TextAutoGenerateResultWidget::sendPrompt,
            mTextAutoGenerateTextLineWidget,
            &TextAutoGenerateTextLineEditWidget::sendPrompt);

    if (mManager) {
        connect(mManager, &TextAutoGenerateText::TextAutoGenerateManager::pluginsInitializedDone, this, [this]() {
            if (auto *plugin = mManager->textAutoGeneratePlugin()) {
                mTextAutoGenerateQuickAskHeaderWidget->setModelList(plugin->models());
            }
        });
    }
    connect(mTextAutoGenerateQuickAskHeaderWidget,
            &TextAutoGenerateQuickAskHeaderWidget::searchText,
            mTextAutoGenerateResultWidget,
            &TextAutoGenerateResultWidget::quickSearchText);

    connect(mTextAutoGenerateResultWidget,
            &TextAutoGenerateResultWidget::closeSearchBarRequested,
            mTextAutoGenerateQuickAskHeaderWidget,
            &TextAutoGenerateQuickAskHeaderWidget::slotCloseQuickSearchRequested);
}

TextAutoGenerateQuickAskViewWidget::~TextAutoGenerateQuickAskViewWidget() = default;

void TextAutoGenerateQuickAskViewWidget::slotConfigureInstances()
{
    TextAutoGenerateTextInstancesManagerDialog dlg(mManager, this);
    if (dlg.exec()) {
        Q_EMIT configureChanged();
    }
}

void TextAutoGenerateQuickAskViewWidget::editMessage(const QByteArray &uuid, const QString &messageStr)
{
    mTextAutoGenerateTextLineWidget->setText(messageStr);
    mTextAutoGenerateTextLineWidget->setUuid(uuid);
}

void TextAutoGenerateQuickAskViewWidget::setChatId(const QByteArray &chatId)
{
    mTextAutoGenerateQuickAskHeaderWidget->setChatId(chatId);
    mTextAutoGenerateResultWidget->setChatId(chatId);
    mTextAutoGenerateTextLineWidget->setChatId(chatId);
}

void TextAutoGenerateQuickAskViewWidget::prepareMessage(const QString &str, const QStringList &attachments, const QList<QByteArray> &tools)
{
    mTextAutoGenerateTextLineWidget->prepareMessage(str, attachments, tools);
}

void TextAutoGenerateQuickAskViewWidget::slotShowInternalToolsMetaData()
{
    TextAutoGenerateToolShowMetaDataDialog dlg(this);
    dlg.setMetaData(mManager->internalToolsMetaData());
    dlg.exec();
}

#include "moc_textautogeneratequickaskviewwidget.cpp"
