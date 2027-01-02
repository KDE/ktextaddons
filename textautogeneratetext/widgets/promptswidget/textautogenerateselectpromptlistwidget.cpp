/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "textautogenerateselectpromptlistwidget.h"
#include "core/models/textautogeneratetextpromptmodel.h"
#include "textautogeneratepromptdialog.h"
#include "textautogenerateselectpromptdelegate.h"
#include <KLocalizedString>
#include <KMessageBox>
#include <QContextMenuEvent>
#include <QMenu>
using namespace TextAutoGenerateText;
using namespace Qt::Literals::StringLiterals;
TextAutoGenerateSelectPromptListWidget::TextAutoGenerateSelectPromptListWidget(QWidget *parent)
    : QListView(parent)
{
    setItemDelegate(new TextAutoGenerateSelectPromptDelegate(this));
    connect(this, &QListView::doubleClicked, this, &TextAutoGenerateSelectPromptListWidget::slotEditPrompt);
}

TextAutoGenerateSelectPromptListWidget::~TextAutoGenerateSelectPromptListWidget() = default;

void TextAutoGenerateSelectPromptListWidget::contextMenuEvent(QContextMenuEvent *event)
{
    QMenu menu(this);
    auto addInstanceAction = new QAction(i18nc("@action", "Add prompt…"), &menu);
    menu.addAction(addInstanceAction);
    connect(addInstanceAction, &QAction::triggered, this, &TextAutoGenerateSelectPromptListWidget::slotAddPrompt);

    if (const QModelIndex index = indexAt(event->pos()); index.isValid()) {
        menu.addSeparator();
        auto editAction = new QAction(QIcon::fromTheme(u"edit-rename"_s), i18nc("@action", "Edit…"), &menu);
        connect(editAction, &QAction::triggered, this, [index, this]() {
            slotEditPrompt(index);
        });
        menu.addAction(editAction);
        const QByteArray uuid = index.data(TextAutoGenerateTextPromptModel::Identifier).toByteArray();
        if (!uuid.isEmpty()) {
            menu.addSeparator();
            const QString name = index.data(TextAutoGenerateTextPromptModel::Name).toString();
            auto removeAction = new QAction(QIcon::fromTheme(u"list-remove"_s), i18nc("@action", "Remove Prompt"), &menu);
            connect(removeAction, &QAction::triggered, this, [name, uuid, this]() {
                if (KMessageBox::warningTwoActions(this,
                                                   i18n("Do you want to remove this prompt (%1)?", name),
                                                   i18nc("@title", "Remove Prompt"),
                                                   KStandardGuiItem::remove(),
                                                   KStandardGuiItem::cancel())
                    == KMessageBox::PrimaryAction) {
                    Q_EMIT removePrompt(uuid);
                }
            });
            menu.addAction(removeAction);
        }
    }
    menu.exec(event->globalPos());
}

void TextAutoGenerateSelectPromptListWidget::slotAddPrompt()
{
    auto dlg = new TextAutoGeneratePromptDialog(this);
    if (dlg->exec()) {
        Q_EMIT addPrompt(dlg->prompt());
    }
    delete dlg;
}

void TextAutoGenerateSelectPromptListWidget::slotEditPrompt(const QModelIndex &index)
{
    auto dlg = new TextAutoGeneratePromptDialog(this);
    dlg->setPrompt(index.data(TextAutoGenerateTextPromptModel::Prompt).value<TextAutoGenerateText::TextAutoGeneratePrompt>());
    if (dlg->exec()) {
        Q_EMIT editPrompt(dlg->prompt());
    }
    delete dlg;
}

#include "moc_textautogenerateselectpromptlistwidget.cpp"
