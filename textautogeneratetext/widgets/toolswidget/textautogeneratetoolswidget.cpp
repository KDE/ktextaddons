/*
  SPDX-FileCopyrightText: 2025-2026 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "textautogeneratetoolswidget.h"
#include "core/mcp/textautogeneratemcptoolsmanager.h"
#include "core/mcp/textautogeneratemcptoolsutils.h"
#include "core/textautogeneratemanager.h"
#include "core/tools/textautogeneratetexttoolpluginmanager.h"
#include "textautogeneratetextwidget_debug.h"
#include "textautogeneratetoolscategorywidget.h"
#include <KConfigGroup>
#include <KLocalizedString>
#include <KSharedConfig>
#include <QLabel>
#include <QMenu>
#include <QToolButton>
#include <QWidgetAction>
#include <TextAddonsWidgets/TextAddonsWidgetFlowLayout>
#include <TextAutoGenerateTextMcpProtocolCore/McpServerManager>
#include <TextAutoGenerateTextMcpProtocolCore/McpServerModel>
#include <kconfig_version.h>
#include <tuple>

using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateText;
namespace
{
constexpr const char *button_property("identifier");
}
TextAutoGenerateToolsWidget::TextAutoGenerateToolsWidget(TextAutoGenerateText::TextAutoGenerateManager *manager, QWidget *parent)
    : QWidget{parent}
    , mManager(manager)
{
    auto mainLayout = new TextAddonsWidgets::TextAddonsWidgetFlowLayout(this);
    mainLayout->setObjectName(u"mainLayout"_s);
    mainLayout->setContentsMargins({});

    auto label = new QLabel(i18nc("@label:textbox", "Tools:"), this);
    label->setObjectName(u"label"_s);
    QFont f = label->font();
    f.setBold(true);
    label->setFont(f);
    mainLayout->addWidget(label);
    mainLayout->setAlignment(label, Qt::AlignBottom);
    mainLayout->setHorizontalSpacing(0);

    const QList<TextAutoGenerateTextToolPluginManager::PluginToolInfo> lst = TextAutoGenerateTextToolPluginManager::self()->activePluginTools();
    if (!lst.isEmpty()) {
        mLocalToolsButton = new QToolButton(this);
        mLocalToolsButton->setObjectName(u"mLocalToolsButton"_s);
        mLocalToolsButton->setToolTip(i18nc("@info:tooltip", "Tools provided by plugins"));
        mLocalToolsButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        mLocalToolsButton->setAutoRaise(true);
        mLocalToolsButton->setCheckable(true);
        // Menu allows to select tools by category
        auto menu = new QMenu(mLocalToolsButton);
        mCategoryWidget = new TextAutoGenerateToolsCategoryWidget(menu);
        mCategoryWidget->setObjectName(u"mCategoryWidget"_s);
        mCategoryWidget->setTools(lst);
        auto widgetAction = new QWidgetAction(menu);
        widgetAction->setDefaultWidget(mCategoryWidget);
        menu->addAction(widgetAction);
        mLocalToolsButton->setMenu(menu);
        mLocalToolsButton->setPopupMode(QToolButton::MenuButtonPopup);

        QList<QByteArray> identifiers;
        identifiers.reserve(lst.count());
        for (const auto &info : lst) {
            identifiers.append(info.identifier);
        }
        connect(mLocalToolsButton, &QToolButton::clicked, this, [this, identifiers](bool checked) {
            mCategoryWidget->setCheckedTools(checked ? identifiers : QList<QByteArray>());
            updateLocalToolsButton();
            saveLocalToolsActivated();
        });
        connect(mCategoryWidget, &TextAutoGenerateToolsCategoryWidget::checkedToolsChanged, this, [this]() {
            updateLocalToolsButton();
            saveLocalToolsActivated();
        });
        mainLayout->addWidget(mLocalToolsButton);
        mCategoryWidget->setCheckedTools(defaultActivatedTools());
        updateLocalToolsButton();
    }
    if (mManager) {
        createMcpServerButtons();
        // Servers added, removed or modified
        auto model = mManager->textAutoGenerateTextMcpServerManager()->mcpServerModel();
        connect(model, &QAbstractItemModel::modelReset, this, &TextAutoGenerateToolsWidget::createMcpServerButtons);
        connect(model, &QAbstractItemModel::rowsInserted, this, &TextAutoGenerateToolsWidget::createMcpServerButtons);
        connect(model, &QAbstractItemModel::rowsRemoved, this, &TextAutoGenerateToolsWidget::createMcpServerButtons);
        connect(model, &QAbstractItemModel::dataChanged, this, &TextAutoGenerateToolsWidget::createMcpServerButtons);
        auto toolsManager = mManager->textAutoGenerateMcpToolsManager();
        connect(toolsManager, &TextAutoGenerateMcpToolsManager::statusChanged, this, &TextAutoGenerateToolsWidget::updateMcpServerButton);
        connect(toolsManager, &TextAutoGenerateMcpToolsManager::toolsChanged, this, &TextAutoGenerateToolsWidget::updateMcpServerButton);
    }
}

QList<QByteArray> TextAutoGenerateToolsWidget::defaultActivatedTools() const
{
    // Group name kept for compatibility, it contains local tools too
    const KSharedConfig::Ptr config = KSharedConfig::openConfig();
    const KConfigGroup group(config, u"MCP Tools"_s);
    return group.readEntry("tools_activated", QList<QByteArray>());
}

void TextAutoGenerateToolsWidget::saveDefaultActivatedTools(const QList<QByteArray> &lst)
{
    const KSharedConfig::Ptr config = KSharedConfig::openConfig();
    KConfigGroup group(config, u"MCP Tools"_s);
    group.writeEntry("tools_activated", lst);
#if KCONFIG_VERSION >= QT_VERSION_CHECK(6, 33, 0)
    group.syncNow();
#else
    group.sync();
#endif
}

void TextAutoGenerateToolsWidget::changeMcpServerActivated(const QByteArray &serverIdentifier, bool state)
{
    QList<QByteArray> lst = defaultActivatedTools();
    // Store identifier of button
    const QByteArray identifier = TextAutoGenerateMcpToolsManager::toolIdentifier(serverIdentifier);
    if (state) {
        if (!lst.contains(identifier)) {
            lst.append(identifier);
        }
    } else {
        lst.removeAll(identifier);
    }
    saveDefaultActivatedTools(lst);
}

void TextAutoGenerateToolsWidget::saveLocalToolsActivated()
{
    QList<QByteArray> lst = defaultActivatedTools();
    lst.removeIf([this](const QByteArray &identifier) {
        return mCategoryWidget->hasTool(identifier);
    });
    lst.append(mCategoryWidget->checkedTools());
    saveDefaultActivatedTools(lst);
}

void TextAutoGenerateToolsWidget::createMcpServerButtons()
{
    // Keep selected servers
    QList<QByteArray> checkedServers;
    if (!mInitialized) {
        checkedServers = defaultActivatedTools();
        mInitialized = true;
    }
    for (auto b : std::as_const(mMcpServerButtons)) {
        if (b->isChecked()) {
            checkedServers.append(b->property(button_property).toByteArray());
        }
        delete b;
    }
    mMcpServerButtons.clear();
    const auto servers = mManager->textAutoGenerateTextMcpServerManager()->mcpServerModel()->mcpServers();
    QHash<QByteArray, QStringList> selectedTools;
    for (const auto &server : servers) {
        if (!server.enabled() || !server.isValid()) {
            continue;
        }
        const QByteArray serverIdentifier = server.identifier();
        if (const auto it = mMcpSelectedTools.constFind(serverIdentifier); it != mMcpSelectedTools.cend()) {
            selectedTools.insert(serverIdentifier, *it);
        }
        auto b = new QToolButton(this);
        b->setText(server.name());
        b->setIcon(server.iconName().isEmpty() ? QIcon::fromTheme(u"network-server-symbolic"_s) : QIcon::fromTheme(server.iconName()));
        b->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        b->setAutoRaise(true);
        b->setCheckable(true);
        b->setProperty(button_property, TextAutoGenerateMcpToolsManager::toolIdentifier(serverIdentifier));
        // Menu allows to select tools of server
        auto menu = new QMenu(b);
        b->setMenu(menu);
        b->setPopupMode(QToolButton::MenuButtonPopup);

        connect(b, &QToolButton::clicked, this, [this, serverIdentifier](bool checked) {
            changeMcpServerActivated(serverIdentifier, checked);
        });

        connect(menu, &QMenu::aboutToShow, this, [this, serverIdentifier]() {
            // Tools are known when server is connected
            mManager->textAutoGenerateMcpToolsManager()->connectServer(serverIdentifier);
        });
        connect(b, &QToolButton::toggled, this, [this, serverIdentifier](bool checked) {
            if (checked) {
                // No tool selected: use all tools again
                if (const auto it = mMcpSelectedTools.constFind(serverIdentifier); it != mMcpSelectedTools.cend() && it->isEmpty()) {
                    mMcpSelectedTools.remove(serverIdentifier);
                    updateMcpServerButton(serverIdentifier);
                }
                // Connect now: tools will be ready when message is sent
                mManager->textAutoGenerateMcpToolsManager()->connectServer(serverIdentifier);
            }
        });
        layout()->addWidget(b);
        mMcpServerButtons.append(b);
        b->setChecked(checkedServers.contains(b->property(button_property).toByteArray()));
    }
    // Forget selection of removed servers
    mMcpSelectedTools = selectedTools;
    for (const auto &server : servers) {
        updateMcpServerButton(server.identifier());
    }
}

void TextAutoGenerateToolsWidget::updateMcpServerButton(const QByteArray &serverIdentifier)
{
    const QByteArray identifier = TextAutoGenerateMcpToolsManager::toolIdentifier(serverIdentifier);
    const auto it = std::find_if(mMcpServerButtons.cbegin(), mMcpServerButtons.cend(), [identifier](QToolButton *b) {
        return b->property(button_property).toByteArray() == identifier;
    });
    if (it == mMcpServerButtons.cend()) {
        return;
    }
    auto toolsManager = mManager->textAutoGenerateMcpToolsManager();
    QString status;
    switch (toolsManager->status(serverIdentifier)) {
    case TextAutoGenerateMcpToolsManager::Status::Disconnected:
        status = i18n("Not connected");
        break;
    case TextAutoGenerateMcpToolsManager::Status::Connecting:
        status = i18n("Connecting…");
        break;
    case TextAutoGenerateMcpToolsManager::Status::Connected:
        if (toolsManager->isReady(serverIdentifier)) {
            const int toolsCount = toolsManager->tools(serverIdentifier).count();
            if (toolsCount == 0) {
                status = toolsManager->allTools(serverIdentifier).isEmpty() ? i18n("No tools found") : i18n("No allowed tools");
            } else {
                status = i18np("1 tool", "%1 tools", toolsCount);
            }
        } else {
            status = i18n("Loading tools…");
        }
        break;
    case TextAutoGenerateMcpToolsManager::Status::Error:
        status = i18n("Error: %1", toolsManager->errorString(serverIdentifier));
        break;
    }
    (*it)->setToolTip(i18n("Tools of MCP server \"%1\" (%2)", (*it)->text().remove(u"&"_s), status));
    fillMcpToolsMenu(*it, serverIdentifier, status);
}

void TextAutoGenerateToolsWidget::fillMcpToolsMenu(QToolButton *button, const QByteArray &serverIdentifier, const QString &status)
{
    QMenu *menu = button->menu();
    menu->clear();
    auto tools = mManager->textAutoGenerateMcpToolsManager()->tools(serverIdentifier);
    if (tools.isEmpty()) {
        auto action = menu->addAction(status);
        action->setEnabled(false);
        return;
    }
    // Tools without group first, then tools grouped by _meta group
    std::sort(tools.begin(), tools.end(), [](const TextAutoGenerateMcpToolsManager::McpTool &left, const TextAutoGenerateMcpToolsManager::McpTool &right) {
        return std::tie(left.groupName, left.name) < std::tie(right.groupName, right.name);
    });
    const auto it = mMcpSelectedTools.constFind(serverIdentifier);
    QString currentGroupName;
    for (const auto &tool : tools) {
        if (tool.groupName != currentGroupName) {
            currentGroupName = tool.groupName;
            menu->addSection(tool.groupTitle.isEmpty() ? tool.groupName : tool.groupTitle);
        }
        auto action = menu->addAction(tool.displayName.isEmpty() ? tool.name : tool.displayName);
        action->setIcon(QIcon::fromTheme(TextAutoGenerateMcpToolsUtils::toolRiskIconName(tool.risk)));
        const QString riskText = TextAutoGenerateMcpToolsUtils::toolRiskText(tool.risk);
        QString tooltipStr;
        if (tool.description.isEmpty()) {
            tooltipStr = u"<qt><b>%1</b></qt>"_s.arg(riskText.toHtmlEscaped());
        } else {
            tooltipStr = u"<qt>%1<br /><b>%2</b></qt>"_s.arg(tool.description.toHtmlEscaped(), riskText.toHtmlEscaped());
        }
        action->setToolTip(tooltipStr);
        action->setData(tool.name);
        action->setCheckable(true);
        action->setChecked(it == mMcpSelectedTools.cend() || it->contains(tool.name));
        connect(action, &QAction::toggled, this, [this, button, serverIdentifier]() {
            slotMcpToolToggled(button, serverIdentifier);
        });
    }
    menu->setToolTipsVisible(true);
}

void TextAutoGenerateToolsWidget::slotMcpToolToggled(QToolButton *button, const QByteArray &serverIdentifier)
{
    const auto actions = button->menu()->actions();
    QStringList toolNames;
    qsizetype toolCount = 0;
    for (const auto action : actions) {
        // Skip group sections
        if (!action->isCheckable()) {
            continue;
        }
        ++toolCount;
        if (action->isChecked()) {
            toolNames.append(action->data().toString());
        }
    }
    if (toolNames.count() == toolCount) {
        mMcpSelectedTools.remove(serverIdentifier);
    } else {
        mMcpSelectedTools.insert(serverIdentifier, toolNames);
    }
    // Selecting a tool selects server
    button->setChecked(!toolNames.isEmpty());
}

TextAutoGenerateToolsWidget::~TextAutoGenerateToolsWidget() = default;

void TextAutoGenerateToolsWidget::updateLocalToolsButton()
{
    const qsizetype count = mCategoryWidget->checkedTools().count();
    mLocalToolsButton->setChecked(count > 0);
    mLocalToolsButton->setText(count > 0 ? i18nc("@action:button", "Local Tools (%1)", count) : i18nc("@action:button", "Local Tools"));
    if (count > 0) {
        const QStringList names = mCategoryWidget->checkedToolsName();
        QString listtool = u"<ul>"_s;
        for (const auto &name : names) {
            listtool.append(u"<li>%1</li>"_s.arg(name));
        }
        listtool += u"</ul>"_s;
        QString toolTip = u"<qt><b>"_s + i18nc("@info:tooltip", "Tools:") + u"</b>"_s;
        toolTip += listtool + u"</qt>"_s;
        mLocalToolsButton->setToolTip(toolTip);
    } else {
        mLocalToolsButton->setToolTip({});
    }
}

QList<QByteArray> TextAutoGenerateToolsWidget::generateListOfActiveTools() const
{
    QList<QByteArray> activeTools;
    if (mCategoryWidget) {
        activeTools = mCategoryWidget->checkedTools();
    }
    for (const auto b : std::as_const(mMcpServerButtons)) {
        if (b->isChecked()) {
            const QByteArray identifier = b->property(button_property).toByteArray();
            const QByteArray serverIdentifier = TextAutoGenerateMcpToolsManager::serverIdentifier(identifier);
            if (const auto it = mMcpSelectedTools.constFind(serverIdentifier); !serverIdentifier.isEmpty() && it != mMcpSelectedTools.cend()) {
                for (const QString &toolName : *it) {
                    activeTools.append(TextAutoGenerateMcpToolsManager::toolIdentifier(serverIdentifier, toolName));
                }
            } else {
                activeTools.append(identifier);
            }
        }
    }
    return activeTools;
}

void TextAutoGenerateToolsWidget::disableTools()
{
    if (mCategoryWidget) {
        mCategoryWidget->setCheckedTools({});
        updateLocalToolsButton();
    }
    for (const auto &b : std::as_const(mMcpServerButtons)) {
        b->setChecked(false);
    }
}

void TextAutoGenerateToolsWidget::setActivatedTools(const QList<QByteArray> &lst)
{
    disableTools();
    mMcpSelectedTools.clear();
    bool foundTools = false;
    QList<QByteArray> localTools;
    for (const auto &b : lst) {
        if (mCategoryWidget && mCategoryWidget->hasTool(b)) {
            localTools.append(b);
            foundTools = true;
            continue;
        }
        // One tool of MCP server: select server button
        const QString mcpToolName = TextAutoGenerateMcpToolsManager::toolName(b);
        const QByteArray identifier =
            mcpToolName.isEmpty() ? b : TextAutoGenerateMcpToolsManager::toolIdentifier(TextAutoGenerateMcpToolsManager::serverIdentifier(b));
        const auto it = std::find_if(mMcpServerButtons.constBegin(), mMcpServerButtons.constEnd(), [identifier](QToolButton *button) {
            return button->property(button_property).toByteArray() == identifier;
        });
        if (it != mMcpServerButtons.cend()) {
            if (!mcpToolName.isEmpty()) {
                mMcpSelectedTools[TextAutoGenerateMcpToolsManager::serverIdentifier(b)].append(mcpToolName);
            }
            (*it)->setChecked(true);
            foundTools = true;
        } else {
            qCWarning(TEXTAUTOGENERATETEXT_WIDGET_LOG) << "Impossible to find button: " << b;
        }
    }
    if (mCategoryWidget) {
        mCategoryWidget->setCheckedTools(localTools);
        updateLocalToolsButton();
    }
    for (const auto b : std::as_const(mMcpServerButtons)) {
        updateMcpServerButton(TextAutoGenerateMcpToolsManager::serverIdentifier(b->property(button_property).toByteArray()));
    }
    if (foundTools) {
        setVisible(true);
    }
}

void TextAutoGenerateToolsWidget::setDefaultActivatedTools()
{
    setActivatedTools(defaultActivatedTools());
}

#include "moc_textautogeneratetoolswidget.cpp"
