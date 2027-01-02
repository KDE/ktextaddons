/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "mcpserverlistview.h"
#include "client/mcpserverlistviewdelegate.h"
#include "client/mcpserversortfilterproxymodel.h"
#include "models/mcpservermodel.h"
#include "textautogeneratetextmcpprotocol_widgets_debug.h"
#include <KCMultiDialog>
#include <KLocalizedString>
#include <KMessageBox>
#include <KPluginMetaData>
#include <QAction>
#include <QContextMenuEvent>
#include <QIcon>
#include <QMenu>

using namespace TextAutoGenerateTextMcpProtocolWidgets;
using namespace Qt::Literals::StringLiterals;
McpServerListView::McpServerListView(TextAutoGenerateTextMcpProtocolCore::McpServerModel *model, QWidget *parent)
    : QListView(parent)
    , mSortFilterProxyModel(new McpServerSortFilterProxyModel(this))
{
    setItemDelegate(new McpServerListViewDelegate(this));
    setDragEnabled(false);
    if (model) {
        mSortFilterProxyModel->setSourceModel(model);
    }
    setModel(mSortFilterProxyModel);
    connect(this, &QListView::doubleClicked, this, &McpServerListView::slotEditMcpServer);
}

McpServerListView::~McpServerListView() = default;

void McpServerListView::slotSearchChanged(const QString &str)
{
    mSortFilterProxyModel->setFilterString(str);
}

void McpServerListView::setConfigureToolsSupported(bool supported)
{
    mConfigureToolsSupported = supported;
}

void McpServerListView::slotEditMcpServer(const QModelIndex &index)
{
    if (const QByteArray uuid = index.data(TextAutoGenerateTextMcpProtocolCore::McpServerModel::Identifier).toByteArray(); uuid.isEmpty()) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLWIDGETS_LOG) << "invalid mcp instance uuid";
    } else {
        Q_EMIT editServer(uuid);
    }
}

void McpServerListView::slotConfigureServer(const QString &configPath)
{
    const KPluginMetaData metaData(configPath);
    if (metaData.isValid()) {
        KCMultiDialog dlg(this);
        dlg.addModule(metaData);
        dlg.exec();
    } else {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLWIDGETS_LOG) << "invalid metadata from:" << configPath;
    }
}

void McpServerListView::slotExportMcpServer(const QModelIndex &index)
{
    if (const QByteArray uuid = index.data(TextAutoGenerateTextMcpProtocolCore::McpServerModel::Identifier).toByteArray(); uuid.isEmpty()) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLWIDGETS_LOG) << "invalid mcp instance uuid";
    } else {
        Q_EMIT exportServer(uuid);
    }
}

void McpServerListView::contextMenuEvent(QContextMenuEvent *event)
{
    QMenu menu(this);
    auto addServerAction = new QAction(QIcon::fromTheme(u"document-new"_s), i18nc("@action", "Add Server…"), &menu);
    menu.addAction(addServerAction);
    connect(addServerAction, &QAction::triggered, this, &McpServerListView::addServer);

    menu.addSeparator();
    auto importAction = new QAction(QIcon::fromTheme(u"document-import"_s), i18nc("@action", "Import Server…"), &menu);
    menu.addAction(importAction);
    connect(importAction, &QAction::triggered, this, &McpServerListView::importServer);

    if (const QModelIndex index = indexAt(event->pos()); index.isValid()) {
        menu.addSeparator();
        auto editAction = new QAction(QIcon::fromTheme(u"edit-rename"_s), i18nc("@action", "Edit…"), &menu);
        connect(editAction, &QAction::triggered, this, [index, this]() {
            slotEditMcpServer(index);
        });
        menu.addAction(editAction);
        if (mConfigureToolsSupported) {
            menu.addSeparator();
            auto configureToolsAction = new QAction(QIcon::fromTheme(u"configure"_s), i18nc("@action", "Configure Tools…"), &menu);
            connect(configureToolsAction, &QAction::triggered, this, [index, this]() {
                if (const QByteArray uuid = index.data(TextAutoGenerateTextMcpProtocolCore::McpServerModel::Identifier).toByteArray(); uuid.isEmpty()) {
                    qCWarning(TEXTAUTOGENERATEMCPPROTOCOLWIDGETS_LOG) << "invalid identifier";
                } else {
                    Q_EMIT configureTools(uuid);
                }
            });
            menu.addAction(configureToolsAction);
        }

        menu.addSeparator();
        auto exportAction = new QAction(QIcon::fromTheme(u"document-export"_s), i18nc("@action", "Export…"), &menu);
        connect(exportAction, &QAction::triggered, this, [index, this]() {
            slotExportMcpServer(index);
        });
        menu.addAction(exportAction);

        if (const QString configModulePath = index.data(TextAutoGenerateTextMcpProtocolCore::McpServerModel::ConfigModule).toString();
            !configModulePath.isEmpty()) {
            menu.addSeparator();
            auto configureServerAction = new QAction(QIcon::fromTheme(u"configure"_s), i18nc("@action", "Configure Server…"), &menu);
            connect(configureServerAction, &QAction::triggered, this, [configModulePath, this]() {
                slotConfigureServer(configModulePath);
            });
            menu.addAction(configureServerAction);
        }

        menu.addSeparator();
        auto removeAction = new QAction(QIcon::fromTheme(u"list-remove"_s), i18nc("@action", "Remove Server"), &menu);
        connect(removeAction, &QAction::triggered, this, [index, this]() {
            if (const QByteArray uuid = index.data(TextAutoGenerateTextMcpProtocolCore::McpServerModel::Identifier).toByteArray(); uuid.isEmpty()) {
                qCWarning(TEXTAUTOGENERATEMCPPROTOCOLWIDGETS_LOG) << "invalid identifier";
            } else {
                const QString name = index.data(TextAutoGenerateTextMcpProtocolCore::McpServerModel::Name).toString();
                if (KMessageBox::warningTwoActions(this,
                                                   i18nc("@info", "Do you want to remove this server (%1)?", name),
                                                   i18nc("@title:window", "Remove Server"),
                                                   KStandardGuiItem::remove(),
                                                   KStandardGuiItem::cancel())
                    == KMessageBox::PrimaryAction) {
                    Q_EMIT removeServer(uuid);
                }
            }
        });
        menu.addAction(removeAction);
    }
    menu.exec(event->globalPos());
}

#include "moc_mcpserverlistview.cpp"
