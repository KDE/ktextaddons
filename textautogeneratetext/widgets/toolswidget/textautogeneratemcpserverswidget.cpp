/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "textautogeneratemcpserverswidget.h"
#include "core/mcp/textautogeneratemcptoolsmanager.h"
#include "core/mcp/textautogeneratemcptoolsutils.h"
#include "core/textautogeneratemanager.h"
#include <KColorScheme>
#include <KLocalizedString>
#include <QHeaderView>
#include <QScopedValueRollback>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <TextAutoGenerateTextMcpProtocolCore/McpServerManager>
#include <TextAutoGenerateTextMcpProtocolCore/McpServerModel>
#include <TextUtils/TextUtilsColorsAndMessageViewStyle>
#include <algorithm>
#include <tuple>

using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateText;
namespace
{
constexpr int nameColumn = 0;
constexpr int statusColumn = 1;
constexpr int serverIdentifierRole = Qt::UserRole + 1;
constexpr int toolNameRole = Qt::UserRole + 2;
constexpr int groupNameRole = Qt::UserRole + 3;

// Tools are children of server, or of a group
QList<QTreeWidgetItem *> toolItems(const QTreeWidgetItem *serverItem)
{
    QList<QTreeWidgetItem *> items;
    for (int i = 0; i < serverItem->childCount(); ++i) {
        QTreeWidgetItem *child = serverItem->child(i);
        if (child->data(nameColumn, toolNameRole).isValid()) {
            items.append(child);
        }
        for (int j = 0; j < child->childCount(); ++j) {
            items.append(child->child(j));
        }
    }
    return items;
}

Qt::CheckState checkStateOfTools(const QList<QTreeWidgetItem *> &items)
{
    const auto count = std::count_if(items.cbegin(), items.cend(), [](const QTreeWidgetItem *item) {
        return item->checkState(nameColumn) == Qt::Checked;
    });
    if (count == 0) {
        return Qt::Unchecked;
    }
    return count == items.count() ? Qt::Checked : Qt::PartiallyChecked;
}
}

TextAutoGenerateMcpServersWidget::TextAutoGenerateMcpServersWidget(TextAutoGenerateText::TextAutoGenerateManager *manager, QWidget *parent)
    : QWidget{parent}
    , mTreeWidget(new QTreeWidget(this))
    , mManager(manager)
{
    auto mainLayout = new QVBoxLayout(this);
    mainLayout->setObjectName(u"mainLayout"_s);
    mainLayout->setContentsMargins({});

    mTreeWidget->setObjectName(u"mTreeWidget"_s);
    mTreeWidget->setColumnCount(2);
    mTreeWidget->setHeaderHidden(true);
    mTreeWidget->setFrameShape(QFrame::NoFrame);
    mTreeWidget->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    mTreeWidget->header()->setStretchLastSection(false);
    mTreeWidget->header()->setSectionResizeMode(nameColumn, QHeaderView::Stretch);
    mTreeWidget->header()->setSectionResizeMode(statusColumn, QHeaderView::ResizeToContents);
    mainLayout->addWidget(mTreeWidget);

    connect(mTreeWidget, &QTreeWidget::itemChanged, this, &TextAutoGenerateMcpServersWidget::slotItemChanged);
    if (mManager) {
        connect(mTreeWidget, &QTreeWidget::itemExpanded, this, [this](QTreeWidgetItem *item) {
            // Tools are known when server is connected
            if (!item->parent()) {
                mManager->textAutoGenerateMcpToolsManager()->connectServer(item->data(nameColumn, serverIdentifierRole).toByteArray());
            }
            slotGroupExpanded(item, true);
        });
        connect(mTreeWidget, &QTreeWidget::itemCollapsed, this, [this](QTreeWidgetItem *item) {
            slotGroupExpanded(item, false);
        });
        fillServers();
        auto model = mManager->textAutoGenerateTextMcpServerManager()->mcpServerModel();
        connect(model, &QAbstractItemModel::modelReset, this, &TextAutoGenerateMcpServersWidget::fillServers);
        connect(model, &QAbstractItemModel::rowsInserted, this, &TextAutoGenerateMcpServersWidget::fillServers);
        connect(model, &QAbstractItemModel::rowsRemoved, this, &TextAutoGenerateMcpServersWidget::fillServers);
        connect(model, &QAbstractItemModel::dataChanged, this, &TextAutoGenerateMcpServersWidget::fillServers);
        auto toolsManager = mManager->textAutoGenerateMcpToolsManager();
        connect(toolsManager, &TextAutoGenerateMcpToolsManager::statusChanged, this, &TextAutoGenerateMcpServersWidget::updateServer);
        connect(toolsManager, &TextAutoGenerateMcpToolsManager::toolsChanged, this, &TextAutoGenerateMcpServersWidget::updateServer);
        connect(&TextUtils::TextUtilsColorsAndMessageViewStyle::self(),
                &TextUtils::TextUtilsColorsAndMessageViewStyle::needToUpdateColors,
                this,
                &TextAutoGenerateMcpServersWidget::updateServers);
    }
}

TextAutoGenerateMcpServersWidget::~TextAutoGenerateMcpServersWidget() = default;

QSize TextAutoGenerateMcpServersWidget::sizeHint() const
{
    // The menu which contains this widget doesn't follow the size of the tree
    return {fontMetrics().averageCharWidth() * 60, fontMetrics().height() * 16};
}

bool TextAutoGenerateMcpServersWidget::isEmpty() const
{
    return mTreeWidget->topLevelItemCount() == 0;
}

QTreeWidgetItem *TextAutoGenerateMcpServersWidget::serverItem(const QByteArray &serverIdentifier) const
{
    for (int i = 0; i < mTreeWidget->topLevelItemCount(); ++i) {
        QTreeWidgetItem *item = mTreeWidget->topLevelItem(i);
        if (item->data(nameColumn, serverIdentifierRole).toByteArray() == serverIdentifier) {
            return item;
        }
    }
    return nullptr;
}

bool TextAutoGenerateMcpServersWidget::hasServer(const QByteArray &serverIdentifier) const
{
    return serverItem(serverIdentifier) != nullptr;
}

bool TextAutoGenerateMcpServersWidget::toolsAreLoaded(const QByteArray &serverIdentifier) const
{
    const auto toolsManager = mManager->textAutoGenerateMcpToolsManager();
    // A server in error is ready too
    return toolsManager->status(serverIdentifier) == TextAutoGenerateMcpToolsManager::Status::Connected && toolsManager->isReady(serverIdentifier);
}

void TextAutoGenerateMcpServersWidget::fillServers()
{
    {
        const QScopedValueRollback updating(mUpdating, true);
        QSet<QByteArray> expandedServers;
        for (int i = 0; i < mTreeWidget->topLevelItemCount(); ++i) {
            const QTreeWidgetItem *item = mTreeWidget->topLevelItem(i);
            if (item->isExpanded()) {
                expandedServers.insert(item->data(nameColumn, serverIdentifierRole).toByteArray());
            }
        }
        mTreeWidget->clear();
        const auto servers = mManager->textAutoGenerateTextMcpServerManager()->mcpServerModel()->mcpServers();
        for (const auto &server : servers) {
            if (!server.enabled() || !server.isValid()) {
                continue;
            }
            auto item = new QTreeWidgetItem(mTreeWidget, {server.name()});
            item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable);
            item->setData(nameColumn, serverIdentifierRole, server.identifier());
            item->setIcon(nameColumn, QIcon::fromTheme(server.iconName().isEmpty() ? u"network-server-symbolic"_s : server.iconName()));
            fillTools(item);
            updateServerState(item);
            updateCheckStates(item);
        }
        // Forget selection of removed servers
        mCheckedServers.removeIf([this](const QByteArray &identifier) {
            return !hasServer(identifier);
        });
        mCheckedTools.removeIf([this](const auto &it) {
            return !hasServer(it.key());
        });
        for (const QByteArray &identifier : std::as_const(expandedServers)) {
            if (QTreeWidgetItem *item = serverItem(identifier)) {
                item->setExpanded(true);
            }
        }
    }
    Q_EMIT serversChanged();
    // Servers are disconnected when their settings change
    connectCheckedServers();
}

void TextAutoGenerateMcpServersWidget::updateServers()
{
    const QScopedValueRollback updating(mUpdating, true);
    for (int i = 0; i < mTreeWidget->topLevelItemCount(); ++i) {
        updateServerState(mTreeWidget->topLevelItem(i));
        updateCheckStates(mTreeWidget->topLevelItem(i));
    }
}

void TextAutoGenerateMcpServersWidget::connectCheckedServers()
{
    const QSet<QByteArray> servers = mCheckedServers;
    for (const QByteArray &serverIdentifier : servers) {
        mManager->textAutoGenerateMcpToolsManager()->connectServer(serverIdentifier);
    }
}

void TextAutoGenerateMcpServersWidget::slotGroupExpanded(const QTreeWidgetItem *item, bool expanded)
{
    const QVariant groupName = item->data(nameColumn, groupNameRole);
    if (mUpdating || !groupName.isValid()) {
        return;
    }
    const std::pair group{item->parent()->data(nameColumn, serverIdentifierRole).toByteArray(), groupName.toString()};
    if (expanded) {
        mCollapsedGroups.remove(group);
    } else {
        mCollapsedGroups.insert(group);
    }
}

void TextAutoGenerateMcpServersWidget::updateServer(const QByteArray &serverIdentifier)
{
    QTreeWidgetItem *item = serverItem(serverIdentifier);
    if (!item) {
        return;
    }
    {
        const QScopedValueRollback updating(mUpdating, true);
        fillTools(item);
        updateServerState(item);
        updateCheckStates(item);
    }
    Q_EMIT serversChanged();
}

void TextAutoGenerateMcpServersWidget::fillTools(QTreeWidgetItem *serverItem)
{
    const int oldCount = serverItem->childCount();
    const QByteArray serverIdentifier = serverItem->data(nameColumn, serverIdentifierRole).toByteArray();
    auto tools = mManager->textAutoGenerateMcpToolsManager()->tools(serverIdentifier);
    // Tools without group first, then tools grouped by _meta group
    std::sort(tools.begin(), tools.end(), [](const TextAutoGenerateMcpToolsManager::McpTool &left, const TextAutoGenerateMcpToolsManager::McpTool &right) {
        return std::tie(left.groupName, left.name) < std::tie(right.groupName, right.name);
    });
    QTreeWidgetItem *parentItem = serverItem;
    QString currentGroupName;
    for (const auto &tool : std::as_const(tools)) {
        if (tool.groupName != currentGroupName) {
            currentGroupName = tool.groupName;
            parentItem = new QTreeWidgetItem(serverItem, {tool.groupTitle.isEmpty() ? tool.groupName : tool.groupTitle});
            parentItem->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable);
            parentItem->setData(nameColumn, groupNameRole, tool.groupName);
            QFont f = parentItem->font(nameColumn);
            f.setBold(true);
            parentItem->setFont(nameColumn, f);
            parentItem->setExpanded(!mCollapsedGroups.contains({serverIdentifier, tool.groupName}));
        }
        auto item = new QTreeWidgetItem(parentItem, {tool.displayName.isEmpty() ? tool.name : tool.displayName});
        item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable);
        item->setData(nameColumn, toolNameRole, tool.name);
        item->setIcon(nameColumn, QIcon::fromTheme(TextAutoGenerateMcpToolsUtils::toolRiskIconName(tool.risk)));
        const QString riskText = TextAutoGenerateMcpToolsUtils::toolRiskText(tool.risk).toHtmlEscaped();
        item->setToolTip(nameColumn,
                         tool.description.isEmpty() ? u"<qt><b>%1</b></qt>"_s.arg(riskText)
                                                    : u"<qt>%1<br /><b>%2</b></qt>"_s.arg(tool.description.toHtmlEscaped(), riskText));
    }
    if (tools.isEmpty()) {
        // Without child the server could not be expanded. updateServerState() sets its text
        auto item = new QTreeWidgetItem(serverItem);
        item->setFlags(Qt::NoItemFlags);
    }
    // Removed last: a server without child would be collapsed
    for (int i = 0; i < oldCount; ++i) {
        delete serverItem->child(0);
    }
}

void TextAutoGenerateMcpServersWidget::updateServerState(QTreeWidgetItem *serverItem)
{
    const QByteArray serverIdentifier = serverItem->data(nameColumn, serverIdentifierRole).toByteArray();
    const auto toolsManager = mManager->textAutoGenerateMcpToolsManager();
    QString status;
    QString toolTip;
    KColorScheme::ForegroundRole role = KColorScheme::InactiveText;
    switch (toolsManager->status(serverIdentifier)) {
    case TextAutoGenerateMcpToolsManager::Status::Disconnected:
        status = i18n("Not connected");
        break;
    case TextAutoGenerateMcpToolsManager::Status::Connecting:
        status = i18n("Connecting…");
        role = KColorScheme::NeutralText;
        break;
    case TextAutoGenerateMcpToolsManager::Status::Connected:
        if (!toolsManager->isReady(serverIdentifier)) {
            status = i18n("Loading tools…");
            role = KColorScheme::NeutralText;
        } else if (const int count = toolsManager->tools(serverIdentifier).count(); count == 0) {
            status = toolsManager->allTools(serverIdentifier).isEmpty() ? i18n("No tools found") : i18n("No allowed tools");
        } else {
            role = KColorScheme::PositiveText;
            if (const auto it = mCheckedTools.constFind(serverIdentifier); it == mCheckedTools.cend()) {
                status = i18np("1 tool", "%1 tools", count);
            } else {
                // The server can stop providing a checked tool
                const auto tools = toolsManager->tools(serverIdentifier);
                const auto checkedCount = std::count_if(tools.cbegin(), tools.cend(), [&it](const TextAutoGenerateMcpToolsManager::McpTool &tool) {
                    return it->contains(tool.name);
                });
                status = i18np("%2 of 1 tool", "%2 of %1 tools", count, checkedCount);
                if (checkedCount == 0) {
                    role = KColorScheme::NeutralText;
                }
            }
        }
        break;
    case TextAutoGenerateMcpToolsManager::Status::Error:
        status = i18nc("@info:status", "Error");
        toolTip = toolsManager->errorString(serverIdentifier);
        role = KColorScheme::NegativeText;
        break;
    }
    const QString richToolTip = toolTip.isEmpty() ? QString() : u"<qt>%1</qt>"_s.arg(toolTip.toHtmlEscaped());
    serverItem->setText(statusColumn, status);
    if (QTreeWidgetItem *child = serverItem->child(0); child && child->flags() == Qt::NoItemFlags) {
        child->setText(nameColumn, toolTip.isEmpty() ? status : toolTip);
        child->setToolTip(nameColumn, richToolTip);
    }
    serverItem->setToolTip(statusColumn, richToolTip);
    serverItem->setForeground(statusColumn, TextUtils::TextUtilsColorsAndMessageViewStyle::self().schemeView().foreground(role));
}

void TextAutoGenerateMcpServersWidget::updateCheckStates(QTreeWidgetItem *serverItem)
{
    const QByteArray serverIdentifier = serverItem->data(nameColumn, serverIdentifierRole).toByteArray();
    const bool checked = mCheckedServers.contains(serverIdentifier);
    const auto it = mCheckedTools.constFind(serverIdentifier);
    const bool allTools = it == mCheckedTools.cend();
    const auto items = toolItems(serverItem);
    for (QTreeWidgetItem *item : items) {
        const bool toolChecked = checked && (allTools || it->contains(item->data(nameColumn, toolNameRole).toString()));
        item->setCheckState(nameColumn, toolChecked ? Qt::Checked : Qt::Unchecked);
    }
    for (int i = 0; i < serverItem->childCount(); ++i) {
        QTreeWidgetItem *child = serverItem->child(i);
        if (child->data(nameColumn, groupNameRole).isValid()) {
            child->setCheckState(nameColumn, checkStateOfTools(toolItems(child)));
        }
    }
    if (!checked || allTools) {
        serverItem->setCheckState(nameColumn, checked ? Qt::Checked : Qt::Unchecked);
    } else {
        serverItem->setCheckState(nameColumn, toolsAreLoaded(serverIdentifier) ? checkStateOfTools(items) : Qt::PartiallyChecked);
    }
}

void TextAutoGenerateMcpServersWidget::slotItemChanged(QTreeWidgetItem *item, int column)
{
    if (mUpdating || column != nameColumn) {
        return;
    }
    QTreeWidgetItem *server = item;
    while (server->parent()) {
        server = server->parent();
    }
    const QByteArray serverIdentifier = server->data(nameColumn, serverIdentifierRole).toByteArray();
    if (item == server) {
        mCheckedTools.remove(serverIdentifier);
        if (item->checkState(nameColumn) == Qt::Unchecked) {
            mCheckedServers.remove(serverIdentifier);
        } else {
            mCheckedServers.insert(serverIdentifier);
        }
    } else {
        if (item->data(nameColumn, groupNameRole).isValid()) {
            const QScopedValueRollback updating(mUpdating, true);
            const auto groupItems = toolItems(item);
            for (QTreeWidgetItem *toolItem : groupItems) {
                toolItem->setCheckState(nameColumn, item->checkState(nameColumn));
            }
        }
        const auto items = toolItems(server);
        QStringList toolNames;
        for (const QTreeWidgetItem *toolItem : items) {
            if (toolItem->checkState(nameColumn) == Qt::Checked) {
                toolNames.append(toolItem->data(nameColumn, toolNameRole).toString());
            }
        }
        if (toolNames.isEmpty()) {
            mCheckedServers.remove(serverIdentifier);
            mCheckedTools.remove(serverIdentifier);
        } else {
            mCheckedServers.insert(serverIdentifier);
            if (toolNames.count() == items.count()) {
                mCheckedTools.remove(serverIdentifier);
            } else {
                mCheckedTools.insert(serverIdentifier, toolNames);
            }
        }
    }
    {
        const QScopedValueRollback updating(mUpdating, true);
        updateServerState(server);
        updateCheckStates(server);
    }
    Q_EMIT checkedToolsChanged(serverIdentifier);
    if (item == server && mCheckedServers.contains(serverIdentifier)) {
        // Connect now: tools will be ready when message is sent
        mManager->textAutoGenerateMcpToolsManager()->connectServer(serverIdentifier);
    }
}

QList<QByteArray> TextAutoGenerateMcpServersWidget::checkedTools() const
{
    QList<QByteArray> identifiers;
    for (int i = 0; i < mTreeWidget->topLevelItemCount(); ++i) {
        const QByteArray serverIdentifier = mTreeWidget->topLevelItem(i)->data(nameColumn, serverIdentifierRole).toByteArray();
        if (!mCheckedServers.contains(serverIdentifier)) {
            continue;
        }
        if (const auto it = mCheckedTools.constFind(serverIdentifier); it != mCheckedTools.cend()) {
            const bool loaded = toolsAreLoaded(serverIdentifier);
            const auto tools = mManager->textAutoGenerateMcpToolsManager()->tools(serverIdentifier);
            for (const QString &toolName : *it) {
                // The server can stop providing a checked tool
                const bool available = !loaded || std::any_of(tools.cbegin(), tools.cend(), [&toolName](const auto &tool) {
                    return tool.name == toolName;
                });
                if (available) {
                    identifiers.append(TextAutoGenerateMcpToolsManager::toolIdentifier(serverIdentifier, toolName));
                }
            }
        } else {
            identifiers.append(TextAutoGenerateMcpToolsManager::toolIdentifier(serverIdentifier));
        }
    }
    return identifiers;
}

void TextAutoGenerateMcpServersWidget::setCheckedTools(const QList<QByteArray> &identifiers)
{
    mCheckedServers.clear();
    mCheckedTools.clear();
    for (const QByteArray &identifier : identifiers) {
        const QByteArray serverIdentifier = TextAutoGenerateMcpToolsManager::serverIdentifier(identifier);
        if (!hasServer(serverIdentifier)) {
            continue;
        }
        mCheckedServers.insert(serverIdentifier);
        if (const QString toolName = TextAutoGenerateMcpToolsManager::toolName(identifier); !toolName.isEmpty()) {
            mCheckedTools[serverIdentifier].append(toolName);
        }
    }
    updateServers();
    connectCheckedServers();
}

QStringList TextAutoGenerateMcpServersWidget::checkedServersDescription() const
{
    QStringList descriptions;
    for (int i = 0; i < mTreeWidget->topLevelItemCount(); ++i) {
        const QTreeWidgetItem *item = mTreeWidget->topLevelItem(i);
        if (item->checkState(nameColumn) != Qt::Unchecked) {
            descriptions.append(i18nc("Name of MCP server (status)", "%1 (%2)", item->text(nameColumn), item->text(statusColumn)));
        }
    }
    return descriptions;
}

#include "moc_textautogeneratemcpserverswidget.cpp"
