/*
  SPDX-FileCopyrightText: 2025-2026 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "textautogeneratetoolswidgettest.h"
#include "core/mcp/textautogeneratemcptoolsmanager.h"
#include "core/textautogeneratemanager.h"
#include "fakemcpserver.h"
#include "widgets/toolswidget/textautogeneratetoolswidget.h"
#include <KConfigGroup>
#include <KSharedConfig>
#include <QLabel>
#include <QMenu>
#include <QStandardPaths>
#include <QTest>
#include <QToolButton>
#include <QTreeWidget>
#include <TextAddonsWidgets/TextAddonsWidgetFlowLayout>
#include <TextAutoGenerateTextMcpProtocolCore/McpServerManager>
#include <TextAutoGenerateTextMcpProtocolCore/McpServerModel>
QTEST_MAIN(TextAutoGenerateToolsWidgetTest)
using namespace Qt::Literals::StringLiterals;
TextAutoGenerateToolsWidgetTest::TextAutoGenerateToolsWidgetTest(QObject *parent)
    : QObject{parent}
{
    QStandardPaths::setTestModeEnabled(true);
    KSharedConfig::openConfig()->deleteGroup(u"MCP Tools"_s);
}

void TextAutoGenerateToolsWidgetTest::shouldHaveDefaultValues()
{
    const TextAutoGenerateText::TextAutoGenerateToolsWidget w;
    QVERIFY(w.generateListOfActiveTools().isEmpty());

    auto mainLayout = w.findChild<TextAddonsWidgets::TextAddonsWidgetFlowLayout *>(u"mainLayout"_s);
    QVERIFY(mainLayout);
    QCOMPARE(mainLayout->contentsMargins(), QMargins{});

    auto label = w.findChild<QLabel *>(u"label"_s);
    QVERIFY(label);
    QVERIFY(label->font().bold());
}

void TextAutoGenerateToolsWidgetTest::shouldShowMcpServers()
{
    TextAutoGenerateText::TextAutoGenerateManager manager;
    auto model = manager.textAutoGenerateTextMcpServerManager()->mcpServerModel();
    TextAutoGenerateTextMcpProtocolCore::McpServer server;
    server.setName(u"my server"_s);
    server.createUniqueIdentifier();
    server.setTransportType(TextAutoGenerateTextMcpProtocolCore::McpProtocolPlugin::TransportType::StreamableHttp);
    TextAutoGenerateTextMcpProtocolCore::McpProtocolSettings settings;
    // Nothing listens on this port
    settings.setServerUrl(QUrl(u"http://127.0.0.1:1/mcp"_s));
    server.setSettings(settings);
    model->setMcpServers({server});

    const TextAutoGenerateText::TextAutoGenerateToolsWidget w(&manager);
    QToolButton *button = nullptr;
    const auto buttons = w.findChildren<QToolButton *>();
    for (auto b : buttons) {
        if (b->text() == u"my server"_s) {
            button = b;
        }
    }
    QVERIFY(button);
    QVERIFY(button->isCheckable());
    QVERIFY(!button->toolTip().isEmpty());

    const QByteArray identifier = TextAutoGenerateText::TextAutoGenerateMcpToolsManager::toolIdentifier(server.identifier());
    // Selecting server connects to it
    button->setChecked(true);
    QCOMPARE(w.generateListOfActiveTools(), QList<QByteArray>{identifier});
    QVERIFY(manager.textAutoGenerateMcpToolsManager()->status(server.identifier())
            != TextAutoGenerateText::TextAutoGenerateMcpToolsManager::Status::Disconnected);

    // Server disabled: button is removed
    QVERIFY(model->setData(model->index(0), Qt::Unchecked, Qt::CheckStateRole));
    QVERIFY(w.generateListOfActiveTools().isEmpty());
}

void TextAutoGenerateToolsWidgetTest::shouldRestoreMcpServerSelection()
{
    TextAutoGenerateText::TextAutoGenerateManager manager;
    TextAutoGenerateTextMcpProtocolCore::McpServer server;
    server.setName(u"my server"_s);
    server.createUniqueIdentifier();
    server.setTransportType(TextAutoGenerateTextMcpProtocolCore::McpProtocolPlugin::TransportType::Stdio);
    TextAutoGenerateTextMcpProtocolCore::McpProtocolSettings settings;
    settings.setCommand(u"/does/not/exist"_s);
    server.setSettings(settings);
    manager.textAutoGenerateTextMcpServerManager()->mcpServerModel()->setMcpServers({server});

    TextAutoGenerateText::TextAutoGenerateToolsWidget w(&manager);
    const QByteArray identifier = TextAutoGenerateText::TextAutoGenerateMcpToolsManager::toolIdentifier(server.identifier());
    w.setActivatedTools({identifier});
    QCOMPARE(w.generateListOfActiveTools(), QList<QByteArray>{identifier});
}

void TextAutoGenerateToolsWidgetTest::shouldSelectMcpTools()
{
    FakeMcpServer fakeServer;
    TextAutoGenerateText::TextAutoGenerateManager manager;
    const auto server = fakeServer.mcpServer(u"my server"_s);
    manager.textAutoGenerateTextMcpServerManager()->mcpServerModel()->setMcpServers({server});

    TextAutoGenerateText::TextAutoGenerateToolsWidget w(&manager);
    QToolButton *button = nullptr;
    const auto buttons = w.findChildren<QToolButton *>();
    for (auto b : buttons) {
        if (b->text() == u"my server"_s) {
            button = b;
        }
    }
    QVERIFY(button);
    QVERIFY(button->menu());
    QCOMPARE(button->popupMode(), QToolButton::MenuButtonPopup);

    // Tools are shown when server is connected
    manager.textAutoGenerateMcpToolsManager()->connectServer(server.identifier());
    // Tools without group first, then a section for each group
    QTRY_COMPARE(button->menu()->actions().count(), 3);
    const auto actions = button->menu()->actions();
    QCOMPARE(actions.at(0)->text(), u"weather"_s);
    QVERIFY(actions.at(0)->isCheckable());
    QVERIFY(actions.at(1)->isSeparator());
    QCOMPARE(actions.at(1)->text(), u"Clock"_s);
    QCOMPARE(actions.at(2)->text(), u"get time"_s);
    QVERIFY(actions.at(2)->isCheckable());
    QVERIFY(actions.at(2)->isChecked());

    // Unselect one tool: server is selected with other tool
    actions.at(2)->setChecked(false);
    QVERIFY(button->isChecked());
    const QByteArray getTime = TextAutoGenerateText::TextAutoGenerateMcpToolsManager::toolIdentifier(server.identifier(), u"weather"_s);
    QCOMPARE(w.generateListOfActiveTools(), QList<QByteArray>{getTime});

    // All tools selected again
    actions.at(2)->setChecked(true);
    const QByteArray allTools = TextAutoGenerateText::TextAutoGenerateMcpToolsManager::toolIdentifier(server.identifier());
    QCOMPARE(w.generateListOfActiveTools(), QList<QByteArray>{allTools});

    // No tool: server is not selected
    actions.at(0)->setChecked(false);
    actions.at(2)->setChecked(false);
    QVERIFY(!button->isChecked());
    QVERIFY(w.generateListOfActiveTools().isEmpty());
    // Selecting server selects all tools
    button->setChecked(true);
    QCOMPARE(w.generateListOfActiveTools(), QList<QByteArray>{allTools});

    // Restore selection of one tool
    w.setActivatedTools({getTime});
    QVERIFY(button->isChecked());
    QCOMPARE(w.generateListOfActiveTools(), QList<QByteArray>{getTime});
    QVERIFY(button->menu()->actions().at(0)->isChecked());
    QVERIFY(!button->menu()->actions().at(2)->isChecked());
}

void TextAutoGenerateToolsWidgetTest::shouldRestoreDefaultLocalTools()
{
    // GIVEN
    TextAutoGenerateText::TextAutoGenerateToolsWidget w;
    auto mLocalToolsButton = w.findChild<QToolButton *>(u"mLocalToolsButton"_s);
    if (!mLocalToolsButton) {
        QSKIP("No tool plugin installed");
    }
    auto treeWidget = w.findChild<QTreeWidget *>(u"mTreeWidget"_s);
    QVERIFY(treeWidget);
    QVERIFY(!mLocalToolsButton->isChecked());

    // WHEN
    QTreeWidgetItem *toolItem = treeWidget->topLevelItem(0)->child(0);
    toolItem->setCheckState(0, Qt::Checked);
    const QList<QByteArray> checkedTools = w.generateListOfActiveTools();
    w.setActivatedTools({});
    w.setDefaultActivatedTools();

    // THEN
    QCOMPARE(checkedTools.count(), 1);
    QCOMPARE(w.generateListOfActiveTools(), checkedTools);
    QVERIFY(mLocalToolsButton->isChecked());
    // Restoring a chat doesn't change default tools
    w.setActivatedTools({});
    const TextAutoGenerateText::TextAutoGenerateToolsWidget other;
    QCOMPARE(other.generateListOfActiveTools(), checkedTools);

    // WHEN
    w.setDefaultActivatedTools();
    mLocalToolsButton->click();

    // THEN
    QVERIFY(!mLocalToolsButton->isChecked());
    w.setDefaultActivatedTools();
    QVERIFY(w.generateListOfActiveTools().isEmpty());
}

#include "moc_textautogeneratetoolswidgettest.cpp"
