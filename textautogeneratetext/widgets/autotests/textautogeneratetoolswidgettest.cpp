/*
  SPDX-FileCopyrightText: 2025-2026 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "textautogeneratetoolswidgettest.h"
#include "core/mcp/textautogeneratemcptoolsmanager.h"
#include "core/textautogeneratemanager.h"
#include "core/textautogeneratereply.h"
#include "core/textautogeneratetextinstance.h"
#include "core/textautogeneratetextinstancesmanager.h"
#include "core/textautogeneratetextplugin.h"
#include "core/tools/textautogeneratetexttoolplugin.h"
#include "core/tools/textautogeneratetexttoolpluginconfirmation.h"
#include "fakemcpserver.h"
#include "widgets/common/textautogeneratetextlineeditwidget.h"
#include "widgets/quickask/textautogeneratequickaskwidget.h"
#include "widgets/textautogeneratewidget.h"
#include "widgets/toolswidget/textautogeneratetoolswidget.h"
#include <KConfigGroup>
#include <KSharedConfig>
#include <QApplication>
#include <QDialog>
#include <QHBoxLayout>
#include <QMenu>
#include <QPointer>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTest>
#include <QTimer>
#include <QToolButton>
#include <QTreeWidget>
#include <TextAutoGenerateTextMcpProtocolCore/McpServerManager>
#include <TextAutoGenerateTextMcpProtocolCore/McpServerModel>
#include <algorithm>
#include <memory>
QTEST_MAIN(TextAutoGenerateToolsWidgetTest)
using namespace Qt::Literals::StringLiterals;
namespace
{
class FakeToolPlugin : public TextAutoGenerateText::TextAutoGenerateTextToolPlugin
{
public:
    [[nodiscard]] QString displayName() const override
    {
        return u"fake"_s;
    }
    [[nodiscard]] QString description() const override
    {
        return u"fake"_s;
    }
    [[nodiscard]] int order() const override
    {
        return 0;
    }
    [[nodiscard]] TextAutoGenerateText::TextAutoGenerateTextToolPluginJob *callTool() override
    {
        return nullptr;
    }
    [[nodiscard]] TextToolRisk risk() const override
    {
        return TextToolRisk::Execute;
    }
};

enum class Question {
    ToolPlugin,
    McpTool,
    Elicitation,
    Sampling,
};

void addQuestions()
{
    QTest::addColumn<Question>("question");

    QTest::newRow("tool-plugin") << Question::ToolPlugin;
    QTest::newRow("mcp-tool") << Question::McpTool;
    QTest::newRow("elicitation") << Question::Elicitation;
    QTest::newRow("sampling") << Question::Sampling;
}

// Makes a tool used by \a chatId ask something to the user
void askQuestion(Question question,
                 TextAutoGenerateText::TextAutoGenerateManager &manager,
                 const FakeMcpServer &fakeServer,
                 const QByteArray &serverIdentifier,
                 const QByteArray &chatId)
{
    auto toolsManager = manager.textAutoGenerateMcpToolsManager();
    const auto sendRequest = [&](const QString &method, const QJsonObject &params) {
        if (!chatId.isEmpty()) {
            toolsManager->addToolCallInProgress(serverIdentifier, chatId);
        }
        const QJsonObject request{{"jsonrpc"_L1, u"2.0"_s}, {"id"_L1, u"srv-1"_s}, {"method"_L1, method}, {"params"_L1, params}};
        FakeMcpHttpServer::sendEvents(fakeServer.eventStream, FakeMcpHttpServer::jsonEvent(request));
    };
    switch (question) {
    case Question::ToolPlugin: {
        const FakeToolPlugin toolPlugin;
        manager.textAutoGenerateTextToolPluginConfirmation()->confirmToolCall(chatId, &toolPlugin, {}, &manager, [](bool) { });
        break;
    }
    case Question::McpTool:
        toolsManager->confirmToolCall(chatId, toolsManager->tools(serverIdentifier).at(1), {}, &manager, [](bool) { });
        break;
    case Question::Elicitation:
        sendRequest(u"elicitation/create"_s,
                    {{"mode"_L1, u"form"_s},
                     {"message"_L1, u"Name?"_s},
                     {"requestedSchema"_L1, QJsonObject{{"type"_L1, u"object"_s}, {"properties"_L1, QJsonObject{}}}}});
        break;
    case Question::Sampling: {
        const QJsonObject message{{"role"_L1, u"user"_s}, {"content"_L1, QJsonObject{{"type"_L1, u"text"_s}, {"text"_L1, u"Hello"_s}}}};
        sendRequest(u"sampling/createMessage"_s, {{"messages"_L1, QJsonArray{message}}, {"maxTokens"_L1, 100}});
        break;
    }
    }
}

// Answer to the request sent by askQuestion()
bool isAnswer(const QJsonObject &obj)
{
    return !obj.contains("method"_L1) && obj.value("id"_L1).toString() == u"srv-1"_s;
}

// Rejects dialogs as soon as they are shown
class DialogRejecter
{
public:
    DialogRejecter()
    {
        QObject::connect(&mTimer, &QTimer::timeout, &mTimer, [this]() {
            if (auto dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget())) {
                parent = dialog->parentWidget();
                dialog->reject();
            }
        });
        mTimer.start(10);
    }

    // Parent of the last dialog
    const QWidget *parent = nullptr;

private:
    QTimer mTimer;
};

class FakeReply : public TextAutoGenerateText::TextAutoGenerateReply
{
public:
    FakeReply()
        : TextAutoGenerateText::TextAutoGenerateReply(nullptr, RequestTypes::StreamingChat)
    {
    }

    [[nodiscard]] Response readResponse() const override
    {
        Response response;
        response.response = u"Hi"_s;
        return response;
    }
};

class FakePlugin : public TextAutoGenerateText::TextAutoGenerateTextPlugin
{
public:
    using TextAutoGenerateText::TextAutoGenerateTextPlugin::TextAutoGenerateTextPlugin;

    bool toolsSupport = false;
    QPointer<FakeReply> reply;

    [[nodiscard]] QString translatedPluginName() const override
    {
        return u"fake"_s;
    }
    [[nodiscard]] QString engineName() const override
    {
        return u"fake"_s;
    }
    [[nodiscard]] QString currentModel() const override
    {
        return u"model"_s;
    }
    [[nodiscard]] QString displayName() const override
    {
        return u"fake"_s;
    }
    [[nodiscard]] EngineType engineType() const override
    {
        return EngineType::Local;
    }
    [[nodiscard]] bool hasVisionSupport() const override
    {
        return false;
    }
    [[nodiscard]] bool hasToolsSupport() const override
    {
        return toolsSupport;
    }
    [[nodiscard]] bool hasOcrSupport() const override
    {
        return false;
    }
    [[nodiscard]] bool hasAudioSupport() const override
    {
        return false;
    }
    [[nodiscard]] bool hasThinkSupport() const override
    {
        return false;
    }
    void setCurrentModel(const QString &) override
    {
    }
    void askToAssistant(const QString &) override
    {
    }
    void setDisplayName(const QString &) override
    {
    }
    [[nodiscard]] TextAutoGenerateText::TextAutoGenerateReply *chatCompletion(const TextAutoGenerateText::TextAutoGenerateTextRequest &) override
    {
        reply = new FakeReply;
        return reply;
    }

protected:
    void sendToAssistant(const SendToAssistantInfo &) override
    {
    }
};

QTreeWidget *mcpTreeWidget(const TextAutoGenerateText::TextAutoGenerateToolsWidget &w)
{
    // Its parent is the menu of the button
    auto mcpServersWidget = w.findChild<QWidget *>(u"mMcpServersWidget"_s);
    return mcpServersWidget ? mcpServersWidget->findChild<QTreeWidget *>(u"mTreeWidget"_s) : nullptr;
}
}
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

    auto mainLayout = w.findChild<QHBoxLayout *>(u"mainLayout"_s, Qt::FindDirectChildrenOnly);
    QVERIFY(mainLayout);
    QCOMPARE(mainLayout->contentsMargins(), QMargins{});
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
    auto button = w.findChild<QToolButton *>(u"mMcpServersButton"_s);
    QVERIFY(button);
    QVERIFY(!button->isHidden());
    QVERIFY(!button->isChecked());
    QVERIFY(!button->toolTip().isEmpty());
    QTreeWidget *treeWidget = mcpTreeWidget(w);
    QVERIFY(treeWidget);
    QCOMPARE(treeWidget->topLevelItemCount(), 1);
    QCOMPARE(treeWidget->topLevelItem(0)->text(0), u"my server"_s);

    const QByteArray identifier = TextAutoGenerateText::TextAutoGenerateMcpToolsManager::toolIdentifier(server.identifier());
    // Selecting server connects to it
    treeWidget->topLevelItem(0)->setCheckState(0, Qt::Checked);
    QCOMPARE(w.generateListOfActiveTools(), QList<QByteArray>{identifier});
    QVERIFY(button->isChecked());
    QVERIFY(button->text().contains(u"1"_s));
    QVERIFY(manager.textAutoGenerateMcpToolsManager()->status(server.identifier())
            != TextAutoGenerateText::TextAutoGenerateMcpToolsManager::Status::Disconnected);
    // Used by default in other chats
    const TextAutoGenerateText::TextAutoGenerateToolsWidget other(&manager);
    QCOMPARE(other.generateListOfActiveTools(), QList<QByteArray>{identifier});

    // Server disabled: servers can still be configured
    QVERIFY(model->setData(model->index(0), Qt::Unchecked, Qt::CheckStateRole));
    QVERIFY(w.generateListOfActiveTools().isEmpty());
    QVERIFY(!button->isHidden());
    QVERIFY(!button->isChecked());
    const auto actions = button->menu()->actions();
    QVERIFY(!actions.constFirst()->isVisible());
    QVERIFY(actions.constLast()->isVisible());
    QVERIFY(actions.constLast()->isEnabled());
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
    auto button = w.findChild<QToolButton *>(u"mMcpServersButton"_s);
    QVERIFY(button);
    QTreeWidget *treeWidget = mcpTreeWidget(w);
    QVERIFY(treeWidget);
    QTreeWidgetItem *serverItem = treeWidget->topLevelItem(0);
    QVERIFY(serverItem);
    QCOMPARE(serverItem->childCount(), 1);
    QVERIFY(!(serverItem->child(0)->flags() & Qt::ItemIsUserCheckable));
    QVERIFY(!serverItem->text(1).isEmpty());
    QCOMPARE(serverItem->child(0)->text(0), serverItem->text(1));

    // Expanding server connects to it: tools without group first, then a parent for each group
    serverItem->setExpanded(true);
    QTRY_COMPARE(serverItem->childCount(), 2);
    QVERIFY(serverItem->isExpanded());
    QTreeWidgetItem *weatherItem = serverItem->child(0);
    QCOMPARE(weatherItem->text(0), u"weather"_s);
    QCOMPARE(serverItem->child(1)->text(0), u"Clock"_s);
    QCOMPARE(serverItem->child(1)->childCount(), 1);
    QTreeWidgetItem *timeItem = serverItem->child(1)->child(0);
    QCOMPARE(timeItem->text(0), u"get time"_s);
    QCOMPARE(serverItem->checkState(0), Qt::Unchecked);
    QCOMPARE(weatherItem->checkState(0), Qt::Unchecked);

    // Select one tool
    weatherItem->setCheckState(0, Qt::Checked);
    QCOMPARE(serverItem->checkState(0), Qt::PartiallyChecked);
    QVERIFY(button->isChecked());
    const QByteArray weather = TextAutoGenerateText::TextAutoGenerateMcpToolsManager::toolIdentifier(server.identifier(), u"weather"_s);
    QCOMPARE(w.generateListOfActiveTools(), QList<QByteArray>{weather});

    // All tools selected
    timeItem->setCheckState(0, Qt::Checked);
    QCOMPARE(serverItem->checkState(0), Qt::Checked);
    const QByteArray allTools = TextAutoGenerateText::TextAutoGenerateMcpToolsManager::toolIdentifier(server.identifier());
    QCOMPARE(w.generateListOfActiveTools(), QList<QByteArray>{allTools});

    // No tool: server is not selected
    weatherItem->setCheckState(0, Qt::Unchecked);
    timeItem->setCheckState(0, Qt::Unchecked);
    QCOMPARE(serverItem->checkState(0), Qt::Unchecked);
    QVERIFY(!button->isChecked());
    QVERIFY(w.generateListOfActiveTools().isEmpty());

    // Selecting server selects all tools
    serverItem->setCheckState(0, Qt::Checked);
    QCOMPARE(weatherItem->checkState(0), Qt::Checked);
    QCOMPARE(timeItem->checkState(0), Qt::Checked);
    QCOMPARE(w.generateListOfActiveTools(), QList<QByteArray>{allTools});

    // Restore selection of one tool
    w.setActivatedTools({weather});
    QCOMPARE(serverItem->checkState(0), Qt::PartiallyChecked);
    QCOMPARE(w.generateListOfActiveTools(), QList<QByteArray>{weather});
    QCOMPARE(weatherItem->checkState(0), Qt::Checked);
    QCOMPARE(timeItem->checkState(0), Qt::Unchecked);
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
    treeWidget->topLevelItem(0)->child(0)->setCheckState(0, Qt::Unchecked);

    // THEN
    QVERIFY(!mLocalToolsButton->isChecked());
    w.setDefaultActivatedTools();
    QVERIFY(w.generateListOfActiveTools().isEmpty());
}

void TextAutoGenerateToolsWidgetTest::shouldReconnectModifiedMcpServer()
{
    // GIVEN
    FakeMcpServer fakeServer;
    TextAutoGenerateText::TextAutoGenerateManager manager;
    auto server = fakeServer.mcpServer(u"my server"_s);
    auto model = manager.textAutoGenerateTextMcpServerManager()->mcpServerModel();
    model->setMcpServers({server});
    TextAutoGenerateText::TextAutoGenerateToolsWidget w(&manager);
    w.setActivatedTools({TextAutoGenerateText::TextAutoGenerateMcpToolsManager::toolIdentifier(server.identifier())});
    auto toolsManager = manager.textAutoGenerateMcpToolsManager();
    QTRY_VERIFY(toolsManager->isReady(server.identifier()));

    // WHEN
    auto settings = server.settings();
    settings.setServerUrl(QUrl(settings.serverUrl().toString() + u"?modified"_s));
    server.setSettings(settings);
    QSignalSpy statusChanged(toolsManager, &TextAutoGenerateText::TextAutoGenerateMcpToolsManager::statusChanged);
    model->editMcpServer(server);

    // THEN
    QVERIFY(!statusChanged.isEmpty());
    QTRY_VERIFY(toolsManager->isReady(server.identifier()));
}

void TextAutoGenerateToolsWidgetTest::shouldIgnoreToolsNotProvidedByServer()
{
    // GIVEN
    FakeMcpServer fakeServer;
    TextAutoGenerateText::TextAutoGenerateManager manager;
    const auto server = fakeServer.mcpServer(u"my server"_s);
    manager.textAutoGenerateTextMcpServerManager()->mcpServerModel()->setMcpServers({server});
    TextAutoGenerateText::TextAutoGenerateToolsWidget w(&manager);
    using ToolsManager = TextAutoGenerateText::TextAutoGenerateMcpToolsManager;
    const QByteArray removedTool = ToolsManager::toolIdentifier(server.identifier(), u"removed"_s);

    // WHEN
    w.setActivatedTools({removedTool});

    // THEN the tools are unknown until the server is connected
    QCOMPARE(w.generateListOfActiveTools(), QList<QByteArray>{removedTool});

    // WHEN
    QTRY_VERIFY(manager.textAutoGenerateMcpToolsManager()->isReady(server.identifier()));

    // THEN
    const QTreeWidgetItem *serverItem = mcpTreeWidget(w)->topLevelItem(0);
    QCOMPARE(serverItem->checkState(0), Qt::Unchecked);
    QVERIFY(serverItem->text(1).startsWith(u'0'));
    QVERIFY(!w.findChild<QToolButton *>(u"mMcpServersButton"_s)->isChecked());
    QVERIFY(w.generateListOfActiveTools().isEmpty());

    // WHEN
    const QByteArray weather = ToolsManager::toolIdentifier(server.identifier(), u"weather"_s);
    w.setActivatedTools({removedTool, weather});

    // THEN
    QCOMPARE(serverItem->checkState(0), Qt::PartiallyChecked);
    QVERIFY(serverItem->text(1).startsWith(u'1'));
    QCOMPARE(w.generateListOfActiveTools(), QList<QByteArray>{weather});
}

void TextAutoGenerateToolsWidgetTest::shouldIgnoreToolsOfServerWithoutTools()
{
    // GIVEN
    FakeMcpServer fakeServer;
    fakeServer.tools = QJsonArray{};
    TextAutoGenerateText::TextAutoGenerateManager manager;
    const auto server = fakeServer.mcpServer(u"my server"_s);
    manager.textAutoGenerateTextMcpServerManager()->mcpServerModel()->setMcpServers({server});
    TextAutoGenerateText::TextAutoGenerateToolsWidget w(&manager);
    const QByteArray removedTool = TextAutoGenerateText::TextAutoGenerateMcpToolsManager::toolIdentifier(server.identifier(), u"removed"_s);

    // WHEN
    w.setActivatedTools({removedTool});

    // THEN the tools are unknown until the server is connected
    const QTreeWidgetItem *serverItem = mcpTreeWidget(w)->topLevelItem(0);
    QCOMPARE(serverItem->checkState(0), Qt::PartiallyChecked);
    QCOMPARE(w.generateListOfActiveTools(), QList<QByteArray>{removedTool});

    // WHEN
    QTRY_VERIFY(manager.textAutoGenerateMcpToolsManager()->isReady(server.identifier()));

    // THEN
    QCOMPARE(serverItem->checkState(0), Qt::Unchecked);
    QVERIFY(w.generateListOfActiveTools().isEmpty());
    QVERIFY(!w.findChild<QToolButton *>(u"mMcpServersButton"_s)->isChecked());
}

void TextAutoGenerateToolsWidgetTest::shouldKeepConfigureDialogEnabled()
{
    // GIVEN
    TextAutoGenerateText::TextAutoGenerateManager manager;
    QWidget window;
    TextAutoGenerateText::TextAutoGenerateToolsWidget w(&manager, &window);
    bool dialogFound = false;
    bool dialogEnabled = false;

    // WHEN the widget is disabled while the dialog is open
    QTimer::singleShot(0, &w, [&]() {
        if (auto dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget())) {
            dialogFound = true;
            w.setEnabled(false);
            dialogEnabled = dialog->isEnabled();
            dialog->reject();
        }
    });
    w.findChild<QToolButton *>(u"mMcpServersButton"_s)->menu()->actions().constLast()->trigger();

    // THEN
    QVERIFY(dialogFound);
    QVERIFY(dialogEnabled);
}

void TextAutoGenerateToolsWidgetTest::shouldOnlySendToolsWithModelSupport_data()
{
    QTest::addColumn<bool>("toolsSupport");
    QTest::newRow("supported") << true;
    QTest::newRow("not-supported") << false;
}

void TextAutoGenerateToolsWidgetTest::shouldOnlySendToolsWithModelSupport()
{
    QFETCH(bool, toolsSupport);

    // GIVEN
    FakeMcpServer fakeServer;
    TextAutoGenerateText::TextAutoGenerateManager manager;
    const auto server = fakeServer.mcpServer(u"my server"_s);
    manager.textAutoGenerateTextMcpServerManager()->mcpServerModel()->setMcpServers({server});
    auto instance = new TextAutoGenerateText::TextAutoGenerateTextInstance;
    instance->setInstanceUuid("fake"_ba);
    auto plugin = new FakePlugin(&manager, instance);
    plugin->toolsSupport = toolsSupport;
    instance->setPlugin(plugin);
    manager.textAutoGenerateTextInstancesManager()->addInstance(instance);
    manager.textAutoGenerateTextInstancesManager()->setCurrentinstance("fake"_ba);
    TextAutoGenerateText::TextAutoGenerateTextLineEditWidget w(&manager);
    w.setChatId(manager.createEphemeralChat());
    const QList<QByteArray> tools{TextAutoGenerateText::TextAutoGenerateMcpToolsManager::toolIdentifier(server.identifier())};
    w.setActivatedTools(tools);
    QSignalSpy editingFinishedSpy(&w, &TextAutoGenerateText::TextAutoGenerateTextLineEditWidget::editingFinished);

    // WHEN
    w.setText(u"message"_s);
    w.findChild<QToolButton *>(u"mSendMessage"_s)->click();

    // THEN
    QCOMPARE(editingFinishedSpy.count(), 1);
    QCOMPARE(editingFinishedSpy.at(0).at(2).value<QList<QByteArray>>(), toolsSupport ? tools : QList<QByteArray>{});
    QCOMPARE(w.activatedTools(), tools);
}

void TextAutoGenerateToolsWidgetTest::shouldDefineHandlersBeforeConnectingToDefaultServers_data()
{
    QTest::addColumn<bool>("quickAsk");

    QTest::newRow("main") << false;
    QTest::newRow("quick-ask") << true;
}

void TextAutoGenerateToolsWidgetTest::shouldDefineHandlersBeforeConnectingToDefaultServers()
{
    QFETCH(bool, quickAsk);

    // GIVEN
    FakeMcpServer fakeServer;
    TextAutoGenerateText::TextAutoGenerateManager manager;
    const auto server = fakeServer.mcpServer(u"my server"_s);
    manager.textAutoGenerateTextMcpServerManager()->mcpServerModel()->setMcpServers({server});
    KConfigGroup group(KSharedConfig::openConfig(), u"MCP Tools"_s);
    group.writeEntry("tools_activated", QList<QByteArray>{TextAutoGenerateText::TextAutoGenerateMcpToolsManager::toolIdentifier(server.identifier())});

    // WHEN
    const std::unique_ptr<QWidget> w(quickAsk ? static_cast<QWidget *>(new TextAutoGenerateText::TextAutoGenerateQuickAskWidget(&manager))
                                              : new TextAutoGenerateText::TextAutoGenerateWidget(&manager));
    group.deleteGroup();
    QTRY_VERIFY(!fakeServer.firstRequest(u"initialize"_s).isEmpty());

    // THEN
    const QJsonObject capabilities = fakeServer.firstRequest(u"initialize"_s).value("params"_L1).toObject().value("capabilities"_L1).toObject();
    QVERIFY(capabilities.contains("elicitation"_L1));
    QVERIFY(capabilities.contains("sampling"_L1));
    auto toolsManager = manager.textAutoGenerateMcpToolsManager();
    QTRY_COMPARE(toolsManager->tools(server.identifier()).count(), 2);
    // Only the second tool can modify data
    QVERIFY(!toolsManager->needConfirmation(toolsManager->tools(server.identifier()).at(0)));
    QVERIFY(toolsManager->needConfirmation(toolsManager->tools(server.identifier()).at(1)));
    const FakeToolPlugin toolPlugin;
    QVERIFY(manager.textAutoGenerateTextToolPluginConfirmation()->needConfirmation(&toolPlugin));
}

void TextAutoGenerateToolsWidgetTest::shouldShowConfirmationInExistingWindow()
{
    // GIVEN Quick Ask sharing the manager of a main window
    FakeMcpServer fakeServer;
    TextAutoGenerateText::TextAutoGenerateManager manager;
    const auto server = fakeServer.mcpServer(u"my server"_s);
    manager.textAutoGenerateTextMcpServerManager()->mcpServerModel()->setMcpServers({server});
    auto toolsManager = manager.textAutoGenerateMcpToolsManager();
    auto mainWidget = std::make_unique<TextAutoGenerateText::TextAutoGenerateWidget>(&manager);
    auto quickAsk = std::make_unique<TextAutoGenerateText::TextAutoGenerateQuickAskWidget>(&manager);
    const TextAutoGenerateText::TextAutoGenerateQuickAskWidget secondQuickAsk(&manager);
    toolsManager->connectServer(server.identifier());
    QTRY_COMPARE(toolsManager->tools(server.identifier()).count(), 2);
    const auto tool = toolsManager->tools(server.identifier()).at(1);
    const auto confirmationParent = [&]() {
        const QWidget *parent = nullptr;
        QTimer timer;
        connect(&timer, &QTimer::timeout, this, [&parent]() {
            if (auto dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget())) {
                parent = dialog->parentWidget() ? dialog->parentWidget()->window() : nullptr;
                dialog->reject();
            }
        });
        timer.start(10);
        bool accepted = true;
        toolsManager->confirmToolCall({}, tool, {}, this, [&accepted](bool result) {
            accepted = result;
        });
        return accepted ? nullptr : parent;
    };

    // THEN
    QCOMPARE(confirmationParent(), mainWidget.get());

    // WHEN
    mainWidget.reset();

    // THEN
    QCOMPARE(confirmationParent(), quickAsk.get());

    // WHEN
    quickAsk.reset();

    // THEN
    QCOMPARE(confirmationParent(), &secondQuickAsk);
}

void TextAutoGenerateToolsWidgetTest::shouldShowQuestionInWindowOfChat_data()
{
    addQuestions();
}

void TextAutoGenerateToolsWidgetTest::shouldShowQuestionInWindowOfChat()
{
    QFETCH(Question, question);

    // GIVEN several windows sharing a manager
    FakeMcpServer fakeServer;
    TextAutoGenerateText::TextAutoGenerateManager manager;
    const auto server = fakeServer.mcpServer(u"my server"_s);
    manager.textAutoGenerateTextMcpServerManager()->mcpServerModel()->setMcpServers({server});
    const TextAutoGenerateText::TextAutoGenerateWidget mainWidget(&manager);
    const TextAutoGenerateText::TextAutoGenerateQuickAskWidget quickAsk(&manager);
    const TextAutoGenerateText::TextAutoGenerateQuickAskWidget secondQuickAsk(&manager);
    manager.textAutoGenerateMcpToolsManager()->connectServer(server.identifier());
    QTRY_COMPARE(manager.textAutoGenerateMcpToolsManager()->tools(server.identifier()).count(), 2);
    QTRY_VERIFY(fakeServer.eventStream);
    const QByteArray chatId = secondQuickAsk.findChild<TextAutoGenerateText::TextAutoGenerateTextLineEditWidget *>()->chatId();
    QVERIFY(!chatId.isEmpty());
    DialogRejecter rejecter;

    // WHEN
    askQuestion(question, manager, fakeServer, server.identifier(), chatId);

    // THEN
    QTRY_COMPARE(rejecter.parent, &secondQuickAsk);
}

void TextAutoGenerateToolsWidgetTest::shouldShowQuestionOfHiddenChatInMainWindow()
{
    // GIVEN Quick Ask opened before the main window
    const FakeMcpServer fakeServer;
    TextAutoGenerateText::TextAutoGenerateManager manager;
    const TextAutoGenerateText::TextAutoGenerateQuickAskWidget quickAsk(&manager);
    const TextAutoGenerateText::TextAutoGenerateWidget mainWidget(&manager);
    DialogRejecter rejecter;

    // WHEN
    askQuestion(Question::ToolPlugin, manager, fakeServer, {}, "hidden-chat"_ba);

    // THEN
    QCOMPARE(rejecter.parent, &mainWidget);
}

void TextAutoGenerateToolsWidgetTest::shouldShowQuestionOfSharedChatInQuickAsk()
{
    // GIVEN the chat of Quick Ask also shown in the main window
    const FakeMcpServer fakeServer;
    TextAutoGenerateText::TextAutoGenerateManager manager;
    const TextAutoGenerateText::TextAutoGenerateWidget mainWidget(&manager);
    const TextAutoGenerateText::TextAutoGenerateQuickAskWidget quickAsk(&manager);
    const QByteArray chatId = quickAsk.findChild<TextAutoGenerateText::TextAutoGenerateTextLineEditWidget *>()->chatId();
    QVERIFY(!chatId.isEmpty());
    manager.setCurrentChatId(chatId);
    DialogRejecter rejecter;

    // WHEN
    askQuestion(Question::ToolPlugin, manager, fakeServer, {}, chatId);

    // THEN
    QCOMPARE(rejecter.parent, &quickAsk);
}

void TextAutoGenerateToolsWidgetTest::shouldAnswerServerWhenWindowIsDeleted_data()
{
    QTest::addColumn<Question>("question");

    QTest::newRow("elicitation") << Question::Elicitation;
    QTest::newRow("sampling") << Question::Sampling;
}

void TextAutoGenerateToolsWidgetTest::shouldAnswerServerWhenWindowIsDeleted()
{
    QFETCH(Question, question);

    // GIVEN
    FakeMcpServer fakeServer;
    TextAutoGenerateText::TextAutoGenerateManager manager;
    const auto server = fakeServer.mcpServer(u"my server"_s);
    manager.textAutoGenerateTextMcpServerManager()->mcpServerModel()->setMcpServers({server});
    auto quickAsk = std::make_unique<TextAutoGenerateText::TextAutoGenerateQuickAskWidget>(&manager);
    manager.textAutoGenerateMcpToolsManager()->connectServer(server.identifier());
    QTRY_VERIFY(fakeServer.eventStream);
    askQuestion(question, manager, fakeServer, server.identifier(), {});
    QTRY_VERIFY(QApplication::activeModalWidget());

    // WHEN
    quickAsk.reset();

    // THEN
    QTRY_VERIFY(std::any_of(fakeServer.receivedRequests.cbegin(), fakeServer.receivedRequests.cend(), isAnswer));
    const QJsonObject answer = *std::find_if(fakeServer.receivedRequests.cbegin(), fakeServer.receivedRequests.cend(), isAnswer);
    if (question == Question::Elicitation) {
        QCOMPARE(answer.value("result"_L1).toObject().value("action"_L1).toString(), u"cancel"_s);
    } else {
        QCOMPARE(answer.value("error"_L1).toObject().value("message"_L1).toString(), u"User rejected sampling request"_s);
    }
}

void TextAutoGenerateToolsWidgetTest::shouldSendAnswerOfLlmWhenSamplingIsAccepted()
{
    // GIVEN
    FakeMcpServer fakeServer;
    TextAutoGenerateText::TextAutoGenerateManager manager;
    FakePlugin plugin(nullptr, nullptr);
    plugin.setReady(true);
    manager.textAutoGenerateMcpToolsManager()->setPluginProvider([&plugin]() {
        return &plugin;
    });
    const auto server = fakeServer.mcpServer(u"my server"_s);
    manager.textAutoGenerateTextMcpServerManager()->mcpServerModel()->setMcpServers({server});
    const TextAutoGenerateText::TextAutoGenerateQuickAskWidget quickAsk(&manager);
    manager.textAutoGenerateMcpToolsManager()->connectServer(server.identifier());
    QTRY_VERIFY(fakeServer.eventStream);
    askQuestion(Question::Sampling, manager, fakeServer, server.identifier(), {});
    QTRY_VERIFY(QApplication::activeModalWidget());
    const QPointer<QDialog> dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
    QVERIFY(dialog);

    // WHEN the LLM answers after the dialog is deleted
    dialog->accept();
    QTRY_VERIFY(!dialog);
    QVERIFY(plugin.reply);
    Q_EMIT plugin.reply->finished();

    // THEN
    QTRY_VERIFY(std::any_of(fakeServer.receivedRequests.cbegin(), fakeServer.receivedRequests.cend(), isAnswer));
    const QJsonObject answer = *std::find_if(fakeServer.receivedRequests.cbegin(), fakeServer.receivedRequests.cend(), isAnswer);
    QCOMPARE(answer.value("result"_L1).toObject().value("content"_L1).toObject().value("text"_L1).toString(), u"Hi"_s);
}

void TextAutoGenerateToolsWidgetTest::shouldKeepQuestionEnabled_data()
{
    addQuestions();
}

void TextAutoGenerateToolsWidgetTest::shouldKeepQuestionEnabled()
{
    QFETCH(Question, question);

    // GIVEN
    FakeMcpServer fakeServer;
    TextAutoGenerateText::TextAutoGenerateManager manager;
    const auto server = fakeServer.mcpServer(u"my server"_s);
    manager.textAutoGenerateTextMcpServerManager()->mcpServerModel()->setMcpServers({server});
    const TextAutoGenerateText::TextAutoGenerateWidget w(&manager);
    auto lineEdit = w.findChild<TextAutoGenerateText::TextAutoGenerateTextLineEditWidget *>();
    QVERIFY(lineEdit);
    lineEdit->setEnabled(true);
    manager.textAutoGenerateMcpToolsManager()->connectServer(server.identifier());
    QTRY_COMPARE(manager.textAutoGenerateMcpToolsManager()->tools(server.identifier()).count(), 2);
    QTRY_VERIFY(fakeServer.eventStream);
    bool dialogShown = false;
    bool dialogEnabled = false;
    QTimer timer;
    connect(&timer, &QTimer::timeout, this, [&]() {
        if (auto dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget())) {
            // WHEN
            lineEdit->setEnabled(false);

            dialogShown = true;
            dialogEnabled = dialog->isEnabled();
            dialog->reject();
        }
    });
    timer.start(10);
    askQuestion(question, manager, fakeServer, server.identifier(), {});

    // THEN
    QTRY_VERIFY(dialogShown);
    QVERIFY(dialogEnabled);
}

void TextAutoGenerateToolsWidgetTest::shouldSelectMcpGroup()
{
    // GIVEN
    FakeMcpServer fakeServer;
    TextAutoGenerateText::TextAutoGenerateManager manager;
    const auto server = fakeServer.mcpServer(u"my server"_s);
    manager.textAutoGenerateTextMcpServerManager()->mcpServerModel()->setMcpServers({server});
    TextAutoGenerateText::TextAutoGenerateToolsWidget w(&manager);
    w.setActivatedTools({});
    auto toolsManager = manager.textAutoGenerateMcpToolsManager();
    QTreeWidgetItem *serverItem = mcpTreeWidget(w)->topLevelItem(0);
    serverItem->setExpanded(true);
    QTRY_COMPARE(serverItem->childCount(), 2);

    // WHEN
    serverItem->child(1)->setCheckState(0, Qt::Checked);

    // THEN
    const QByteArray getTime = TextAutoGenerateText::TextAutoGenerateMcpToolsManager::toolIdentifier(server.identifier(), u"get time"_s);
    QCOMPARE(w.generateListOfActiveTools(), QList<QByteArray>{getTime});
    QCOMPARE(serverItem->child(1)->child(0)->checkState(0), Qt::Checked);
    QCOMPARE(serverItem->checkState(0), Qt::PartiallyChecked);
    // A partial selection is used by default in other chats too
    const TextAutoGenerateText::TextAutoGenerateToolsWidget other(&manager);
    QCOMPARE(other.generateListOfActiveTools(), QList<QByteArray>{getTime});

    // WHEN
    serverItem->child(1)->setExpanded(false);
    Q_EMIT toolsManager->toolsChanged(server.identifier());

    // THEN
    QVERIFY(!serverItem->child(1)->isExpanded());
    QCOMPARE(serverItem->child(1)->checkState(0), Qt::Checked);

    // WHEN
    serverItem->child(1)->setCheckState(0, Qt::Unchecked);

    // THEN
    QVERIFY(w.generateListOfActiveTools().isEmpty());
}

void TextAutoGenerateToolsWidgetTest::shouldShowMcpServerError()
{
    // GIVEN
    TextAutoGenerateText::TextAutoGenerateManager manager;
    FakeMcpServer fakeServer;
    auto server = fakeServer.mcpServer(u"my server"_s);
    auto settings = server.settings();
    // Nothing listens on this port
    settings.setServerUrl(QUrl(u"http://127.0.0.1:1/mcp"_s));
    server.setSettings(settings);
    manager.textAutoGenerateTextMcpServerManager()->mcpServerModel()->setMcpServers({server});
    const TextAutoGenerateText::TextAutoGenerateToolsWidget w(&manager);

    // WHEN
    QTreeWidgetItem *serverItem = mcpTreeWidget(w)->topLevelItem(0);
    serverItem->setExpanded(true);

    // THEN
    auto toolsManager = manager.textAutoGenerateMcpToolsManager();
    QTRY_COMPARE(toolsManager->status(server.identifier()), TextAutoGenerateText::TextAutoGenerateMcpToolsManager::Status::Error);
    QCOMPARE(serverItem->childCount(), 1);
    QCOMPARE(serverItem->child(0)->text(0), toolsManager->errorString(server.identifier()));
    QVERIFY(serverItem->toolTip(1).startsWith(u"<qt>"_s));
    QCOMPARE(serverItem->child(0)->toolTip(0), serverItem->toolTip(1));
}

void TextAutoGenerateToolsWidgetTest::shouldKeepSelectionWhenToolsCannotBeListed()
{
    // GIVEN
    FakeMcpServer fakeServer;
    fakeServer.listToolsFails = true;
    TextAutoGenerateText::TextAutoGenerateManager manager;
    const auto server = fakeServer.mcpServer(u"my server"_s);
    manager.textAutoGenerateTextMcpServerManager()->mcpServerModel()->setMcpServers({server});
    TextAutoGenerateText::TextAutoGenerateToolsWidget w(&manager);
    const QByteArray weather = TextAutoGenerateText::TextAutoGenerateMcpToolsManager::toolIdentifier(server.identifier(), u"weather"_s);

    // WHEN
    w.setActivatedTools({weather});
    QTRY_VERIFY(manager.textAutoGenerateMcpToolsManager()->isReady(server.identifier()));

    // THEN
    const QTreeWidgetItem *serverItem = mcpTreeWidget(w)->topLevelItem(0);
    QCOMPARE(serverItem->checkState(0), Qt::PartiallyChecked);
    QCOMPARE(serverItem->child(0)->text(0), u"Internal error"_s);
    QCOMPARE(w.generateListOfActiveTools(), QList<QByteArray>{weather});
}

void TextAutoGenerateToolsWidgetTest::shouldOnlySaveModifiedMcpServer()
{
    // GIVEN
    KSharedConfig::openConfig()->deleteGroup(u"MCP Tools"_s);
    FakeMcpServer fakeServer;
    TextAutoGenerateText::TextAutoGenerateManager manager;
    using ToolsManager = TextAutoGenerateText::TextAutoGenerateMcpToolsManager;
    const QList servers{fakeServer.mcpServer(u"a"_s), fakeServer.mcpServer(u"b"_s), fakeServer.mcpServer(u"c"_s)};
    const QByteArray a = ToolsManager::toolIdentifier(servers.at(0).identifier());
    const QByteArray b = ToolsManager::toolIdentifier(servers.at(1).identifier());
    const QByteArray c = ToolsManager::toolIdentifier(servers.at(2).identifier());
    auto model = manager.textAutoGenerateTextMcpServerManager()->mcpServerModel();
    model->setMcpServers(servers);
    TextAutoGenerateText::TextAutoGenerateToolsWidget w(&manager);
    QTreeWidget *treeWidget = mcpTreeWidget(w);
    treeWidget->topLevelItem(0)->setCheckState(0, Qt::Checked);
    treeWidget->topLevelItem(1)->setCheckState(0, Qt::Checked);
    const auto defaultTools = [&manager]() {
        return TextAutoGenerateText::TextAutoGenerateToolsWidget(&manager).generateListOfActiveTools();
    };
    QCOMPARE(defaultTools(), (QList<QByteArray>{a, b}));

    // WHEN a server is disabled then enabled: it is not selected anymore in the current chat
    QVERIFY(model->setData(model->index(0), Qt::Unchecked, Qt::CheckStateRole));
    QVERIFY(model->setData(model->index(0), Qt::Checked, Qt::CheckStateRole));
    treeWidget->topLevelItem(2)->setCheckState(0, Qt::Checked);

    // THEN
    QCOMPARE(defaultTools(), (QList<QByteArray>{a, b, c}));

    // WHEN the chat uses only one server
    w.setActivatedTools({a});
    treeWidget->topLevelItem(0)->setCheckState(0, Qt::Unchecked);

    // THEN
    QCOMPARE(defaultTools(), (QList<QByteArray>{b, c}));
}

#include "moc_textautogeneratetoolswidgettest.cpp"
