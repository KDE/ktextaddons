/*
  SPDX-FileCopyrightText: 2025-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "textautogeneratetoolswidget.h"
#include "core/mcp/textautogeneratemcptoolsmanager.h"
#include "core/textautogeneratemanager.h"
#include "core/tools/textautogeneratetexttoolpluginmanager.h"
#include "textautogeneratemcpserverswidget.h"
#include "textautogeneratetoolscategorywidget.h"
#include "widgets/mcp/textautogenerateconfiguremcpserversdialog.h"
#include <KConfigGroup>
#include <KLocalizedString>
#include <KSharedConfig>
#include <QHBoxLayout>
#include <QMenu>
#include <QPointer>
#include <QToolButton>
#include <QWidgetAction>
#include <functional>
#include <kconfig_version.h>

using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateText;
namespace
{
QString generateToolTip(const QString &title, const QStringList &names)
{
    QString toolTip = u"<qt><b>%1</b><ul>"_s.arg(title.toHtmlEscaped());
    for (const QString &name : names) {
        toolTip += u"<li>%1</li>"_s.arg(name.toHtmlEscaped());
    }
    toolTip += u"</ul></qt>"_s;
    return toolTip;
}
}
TextAutoGenerateToolsWidget::TextAutoGenerateToolsWidget(TextAutoGenerateText::TextAutoGenerateManager *manager, QWidget *parent)
    : QWidget{parent}
    , mManager(manager)
{
    auto mainLayout = new QHBoxLayout(this);
    mainLayout->setObjectName(u"mainLayout"_s);
    mainLayout->setContentsMargins({});

    const QList<TextAutoGenerateTextToolPluginManager::PluginToolInfo> lst = TextAutoGenerateTextToolPluginManager::self()->activePluginTools();
    if (!lst.isEmpty()) {
        mCategoryWidget = new TextAutoGenerateToolsCategoryWidget(this);
        mCategoryWidget->setObjectName(u"mCategoryWidget"_s);
        mCategoryWidget->setTools(lst);
        mLocalToolsButton = createMenuButton(mCategoryWidget);
        mLocalToolsButton->setObjectName(u"mLocalToolsButton"_s);
        mLocalToolsButton->setIcon(QIcon::fromTheme(u"settings-configure"_s));
        mainLayout->addWidget(mLocalToolsButton);
        // A click must not change the checked state
        connect(mLocalToolsButton, &QToolButton::clicked, this, &TextAutoGenerateToolsWidget::updateLocalToolsButton);
        connect(mCategoryWidget, &TextAutoGenerateToolsCategoryWidget::checkedToolsChanged, this, [this]() {
            updateLocalToolsButton();
            saveLocalToolsActivated();
        });
    }
    if (mManager) {
        mMcpServersWidget = new TextAutoGenerateMcpServersWidget(mManager, this);
        mMcpServersWidget->setObjectName(u"mMcpServersWidget"_s);
        mMcpServersButton = createMenuButton(mMcpServersWidget);
        mMcpServersButton->setObjectName(u"mMcpServersButton"_s);
        mMcpServersButton->setIcon(QIcon::fromTheme(u"network-server-symbolic"_s));
        mainLayout->addWidget(mMcpServersButton);
        connect(mMcpServersButton, &QToolButton::clicked, this, &TextAutoGenerateToolsWidget::updateMcpServersButton);
        QMenu *menu = mMcpServersButton->menu();
        mMcpServersAction = menu->actions().constFirst();
        mNoMcpServerAction = menu->addAction(i18nc("@action:inmenu", "No MCP Server Enabled"));
        mNoMcpServerAction->setEnabled(false);
        menu->addSeparator();
        menu->addAction(QIcon::fromTheme(u"configure"_s),
                        i18nc("@action:inmenu", "Configure MCP Servers…"),
                        this,
                        &TextAutoGenerateToolsWidget::slotConfigureMcpServers);
        connect(mMcpServersWidget, &TextAutoGenerateMcpServersWidget::checkedToolsChanged, this, [this](const QByteArray &serverIdentifier) {
            updateMcpServersButton();
            saveMcpToolsActivated(serverIdentifier);
        });
        connect(mMcpServersWidget, &TextAutoGenerateMcpServersWidget::serversChanged, this, &TextAutoGenerateToolsWidget::updateMcpServersButton);
    }
    setDefaultActivatedTools();
}

TextAutoGenerateToolsWidget::~TextAutoGenerateToolsWidget() = default;

QToolButton *TextAutoGenerateToolsWidget::createMenuButton(QWidget *menuWidget)
{
    auto button = new QToolButton(this);
    button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    button->setAutoRaise(true);
    // Checked when at least one tool is used
    button->setCheckable(true);
    auto menu = new QMenu(button);
    auto widgetAction = new QWidgetAction(menu);
    widgetAction->setDefaultWidget(menuWidget);
    menu->addAction(widgetAction);
    button->setMenu(menu);
    button->setPopupMode(QToolButton::InstantPopup);
    return button;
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

void TextAutoGenerateToolsWidget::saveLocalToolsActivated()
{
    QList<QByteArray> lst = defaultActivatedTools();
    lst.removeIf([this](const QByteArray &identifier) {
        return mCategoryWidget->hasTool(identifier);
    });
    lst.append(mCategoryWidget->checkedTools());
    saveDefaultActivatedTools(lst);
}

void TextAutoGenerateToolsWidget::saveMcpToolsActivated(const QByteArray &serverIdentifier)
{
    // The selection of other servers can be specific to the current chat
    const auto isOtherServer = [&serverIdentifier](const QByteArray &identifier) {
        return TextAutoGenerateMcpToolsManager::serverIdentifier(identifier) != serverIdentifier;
    };
    QList<QByteArray> lst = defaultActivatedTools();
    lst.removeIf(std::not_fn(isOtherServer));
    QList<QByteArray> checkedTools = mMcpServersWidget->checkedTools();
    checkedTools.removeIf(isOtherServer);
    lst.append(checkedTools);
    saveDefaultActivatedTools(lst);
}

void TextAutoGenerateToolsWidget::updateLocalToolsButton()
{
    const QStringList names = mCategoryWidget->checkedToolsName();
    mLocalToolsButton->setChecked(!names.isEmpty());
    mLocalToolsButton->setText(names.isEmpty() ? i18nc("@action:button", "Local Tools") : i18nc("@action:button", "Local Tools (%1)", names.count()));
    mLocalToolsButton->setToolTip(names.isEmpty() ? i18nc("@info:tooltip", "Tools provided by plugins")
                                                  : generateToolTip(i18nc("@info:tooltip", "Tools:"), names));
}

void TextAutoGenerateToolsWidget::updateMcpServersButton()
{
    const QStringList servers = mMcpServersWidget->checkedServersDescription();
    mMcpServersAction->setVisible(!mMcpServersWidget->isEmpty());
    mNoMcpServerAction->setVisible(mMcpServersWidget->isEmpty());
    mMcpServersButton->setChecked(!servers.isEmpty());
    mMcpServersButton->setText(servers.isEmpty() ? i18nc("@action:button", "MCP") : i18nc("@action:button", "MCP (%1)", servers.count()));
    mMcpServersButton->setToolTip(servers.isEmpty() ? i18nc("@info:tooltip", "Tools provided by MCP servers")
                                                    : generateToolTip(i18nc("@info:tooltip", "MCP servers:"), servers));
}

void TextAutoGenerateToolsWidget::slotConfigureMcpServers()
{
    // This widget can be disabled while the dialog is open, which would disable its child dialogs too
    QPointer<TextAutoGenerateConfigureMcpServersDialog> dlg = new TextAutoGenerateConfigureMcpServersDialog(mManager, window());
    dlg->exec();
    delete dlg;
}

QList<QByteArray> TextAutoGenerateToolsWidget::generateListOfActiveTools() const
{
    QList<QByteArray> activeTools;
    if (mCategoryWidget) {
        activeTools = mCategoryWidget->checkedTools();
    }
    if (mMcpServersWidget) {
        activeTools.append(mMcpServersWidget->checkedTools());
    }
    return activeTools;
}

void TextAutoGenerateToolsWidget::setActivatedTools(const QList<QByteArray> &lst)
{
    if (mCategoryWidget) {
        mCategoryWidget->setCheckedTools(lst);
        updateLocalToolsButton();
    }
    if (mMcpServersWidget) {
        mMcpServersWidget->setCheckedTools(lst);
        updateMcpServersButton();
    }
}

void TextAutoGenerateToolsWidget::setDefaultActivatedTools()
{
    setActivatedTools(defaultActivatedTools());
}

#include "moc_textautogeneratetoolswidget.cpp"
