/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "textautogeneratemcptoolsmanagertest.h"
#include "core/mcp/textautogeneratemcptoolsmanager.h"
#include "fakemcpserver.h"
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QPointer>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QTest>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolClientProtocolManager>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolElicitResult>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolRoot>
#include <TextAutoGenerateTextMcpProtocolCore/McpServerManager>
#include <TextAutoGenerateTextMcpProtocolCore/McpServerModel>
using namespace Qt::Literals::StringLiterals;
using TextAutoGenerateText::TextAutoGenerateMcpToolsManager;
QTEST_GUILESS_MAIN(TextAutoGenerateMcpToolsManagerTest)

TextAutoGenerateMcpToolsManagerTest::TextAutoGenerateMcpToolsManagerTest(QObject *parent)
    : QObject{parent}
{
    QStandardPaths::setTestModeEnabled(true);
}

void TextAutoGenerateMcpToolsManagerTest::shouldSanitizeName()
{
    QCOMPARE(TextAutoGenerateMcpToolsManager::sanitizeName(u"get time"_s), "get_time"_ba);
    QCOMPARE(TextAutoGenerateMcpToolsManager::sanitizeName(u"a-b_c.d/é"_s), "a-b_c_d__"_ba);
}

void TextAutoGenerateMcpToolsManagerTest::shouldReplaceToolNames()
{
    const auto createTool = [](const QString &name, const QByteArray &exposedName) {
        TextAutoGenerateMcpToolsManager::McpTool tool;
        tool.name = name;
        tool.exposedName = exposedName;
        return tool;
    };
    const QList<TextAutoGenerateMcpToolsManager::McpTool> tools{createTool(u"edit_mail"_s, "akonadi__edit_mail"_ba),
                                                                createTool(u"edit_mail_draft"_s, "akonadi__edit_mail_draft"_ba),
                                                                createTool(u"openMail"_s, "akonadi__openMail"_ba),
                                                                createTool(u"weather"_s, "akonadi__weather"_ba)};
    QCOMPARE(TextAutoGenerateMcpToolsManager::replaceToolNames(u"Use edit_mail, not openMail."_s, tools), u"Use akonadi__edit_mail, not akonadi__openMail."_s);
    // Longest name, whole words only
    QCOMPARE(TextAutoGenerateMcpToolsManager::replaceToolNames(u"edit_mail_draft edit_mails xedit_mail"_s, tools),
             u"akonadi__edit_mail_draft edit_mails xedit_mail"_s);
    // Already exposed names are not changed
    QCOMPARE(TextAutoGenerateMcpToolsManager::replaceToolNames(u"Use akonadi__edit_mail"_s, tools), u"Use akonadi__edit_mail"_s);
    // Common words are not changed
    QCOMPARE(TextAutoGenerateMcpToolsManager::replaceToolNames(u"Description of weather"_s, tools), u"Description of weather"_s);
    QCOMPARE(TextAutoGenerateMcpToolsManager::replaceToolNames(u"No tool"_s, {}), u"No tool"_s);
}

void TextAutoGenerateMcpToolsManagerTest::shouldConnectAndListTools()
{
    FakeMcpServer fakeServer;
    TextAutoGenerateTextMcpProtocolCore::McpServerManager serverManager;
    const auto server = fakeServer.mcpServer(u"My Server"_s);
    serverManager.mcpServerModel()->addMcpServer(server);
    TextAutoGenerateMcpToolsManager manager(&serverManager);
    QCOMPARE(manager.status(server.identifier()), TextAutoGenerateMcpToolsManager::Status::Disconnected);

    QSignalSpy toolsChangedSpy(&manager, &TextAutoGenerateMcpToolsManager::toolsChanged);
    manager.connectServer(server.identifier());
    QCOMPARE(manager.status(server.identifier()), TextAutoGenerateMcpToolsManager::Status::Connecting);
    QTRY_COMPARE(toolsChangedSpy.count(), 1);
    QCOMPARE(manager.status(server.identifier()), TextAutoGenerateMcpToolsManager::Status::Connected);

    const auto tools = manager.tools(server.identifier());
    QCOMPARE(tools.count(), 2);
    QCOMPARE(tools.at(0).name, u"weather"_s);
    QCOMPARE(tools.at(0).exposedName, "My_Server__weather"_ba);
    QCOMPARE(tools.at(0).risk, TextAutoGenerateMcpToolsManager::ToolRisk::ReadOnly);
    QCOMPARE(tools.at(1).exposedName, "My_Server__get_time"_ba);
    QCOMPARE(tools.at(1).risk, TextAutoGenerateMcpToolsManager::ToolRisk::Destructive);
    // Group is defined in _meta
    QVERIFY(tools.at(0).groupName.isEmpty());
    QVERIFY(tools.at(0).groupTitle.isEmpty());
    QCOMPARE(tools.at(1).groupName, u"clock"_s);
    QCOMPARE(tools.at(1).groupTitle, u"Clock"_s);
    QVERIFY(manager.tool("My_Server__get_time"_ba).has_value());
    QCOMPARE(manager.tool("My_Server__get_time"_ba)->name, u"get time"_s);
    // Tool name without server prefix
    QCOMPARE(manager.tool("get_time"_ba)->exposedName, "My_Server__get_time"_ba);
    QVERIFY(!manager.tool("unknown"_ba).has_value());
    QVERIFY(manager.client(server.identifier()));

    const auto metaData = manager.toolsMetaData({server.identifier()});
    QCOMPARE(metaData.count(), 2);
    const QJsonObject function = metaData.at(0).value("function"_L1).toObject();
    QCOMPARE(metaData.at(0).value("type"_L1).toString(), u"function"_s);
    QCOMPARE(function.value("name"_L1).toString(), u"My_Server__weather"_s);
    QCOMPARE(function.value("description"_L1).toString(), u"Description of weather"_s);
    QCOMPARE(function.value("parameters"_L1).toObject().value("properties"_L1).toObject().keys(), QStringList{u"city"_s});
    // Other servers are not used
    QVERIFY(manager.toolsMetaData({"unknown"_ba}).isEmpty());
}

void TextAutoGenerateMcpToolsManagerTest::shouldReportErrorForInvalidServer()
{
    TextAutoGenerateTextMcpProtocolCore::McpServerManager serverManager;
    TextAutoGenerateMcpToolsManager manager(&serverManager);
    manager.connectServer("unknown"_ba);
    QCOMPARE(manager.status("unknown"_ba), TextAutoGenerateMcpToolsManager::Status::Error);
    QVERIFY(!manager.errorString("unknown"_ba).isEmpty());
}

void TextAutoGenerateMcpToolsManagerTest::shouldReportErrorWhenToolsCannotBeListed()
{
    // GIVEN
    FakeMcpServer fakeServer;
    fakeServer.listToolsFails = true;
    TextAutoGenerateTextMcpProtocolCore::McpServerManager serverManager;
    const auto server = fakeServer.mcpServer(u"foo"_s);
    serverManager.mcpServerModel()->addMcpServer(server);
    TextAutoGenerateMcpToolsManager manager(&serverManager);

    // WHEN
    manager.connectServer(server.identifier());

    // THEN
    QTRY_COMPARE(manager.status(server.identifier()), TextAutoGenerateMcpToolsManager::Status::Error);
    QCOMPARE(manager.errorString(server.identifier()), u"Internal error"_s);
    QVERIFY(manager.isReady(server.identifier()));
    // Session is closed
    QTRY_COMPARE(fakeServer.server.requests("DELETE").count(), 1);

    // WHEN
    fakeServer.listToolsFails = false;
    manager.connectServer(server.identifier());

    // THEN
    QTRY_COMPARE(manager.tools(server.identifier()).count(), 2);
    QCOMPARE(manager.status(server.identifier()), TextAutoGenerateMcpToolsManager::Status::Connected);
    QVERIFY(manager.errorString(server.identifier()).isEmpty());
}

void TextAutoGenerateMcpToolsManagerTest::shouldKeepToolsWhenRefreshFails_data()
{
    QTest::addColumn<QJsonArray>("tools");

    QTest::newRow("tools") << QJsonArray{tool(u"foo"_s)};
    QTest::newRow("no-tools") << QJsonArray{};
}

void TextAutoGenerateMcpToolsManagerTest::shouldKeepToolsWhenRefreshFails()
{
    QFETCH(QJsonArray, tools);

    // GIVEN
    FakeMcpServer fakeServer;
    fakeServer.tools = tools;
    TextAutoGenerateTextMcpProtocolCore::McpServerManager serverManager;
    const auto server = fakeServer.mcpServer(u"foo"_s);
    serverManager.mcpServerModel()->addMcpServer(server);
    TextAutoGenerateMcpToolsManager manager(&serverManager);
    manager.connectServer(server.identifier());
    QTRY_VERIFY(manager.isReady(server.identifier()));
    QTRY_VERIFY(fakeServer.eventStream);

    // WHEN
    fakeServer.listToolsFails = true;
    QSignalSpy toolsChangedSpy(&manager, &TextAutoGenerateMcpToolsManager::toolsChanged);
    const QJsonObject notification{{"jsonrpc"_L1, u"2.0"_s}, {"method"_L1, u"notifications/tools/list_changed"_s}};
    FakeMcpHttpServer::sendEvents(fakeServer.eventStream, FakeMcpHttpServer::jsonEvent(notification));

    // THEN
    QTRY_COMPARE(toolsChangedSpy.count(), 1);
    QCOMPARE(manager.status(server.identifier()), TextAutoGenerateMcpToolsManager::Status::Connected);
    QCOMPARE(manager.tools(server.identifier()).count(), tools.count());
}

void TextAutoGenerateMcpToolsManagerTest::shouldDeleteFailedClientWhenRetrying()
{
    // GIVEN a server which can't be reached
    FakeMcpServer fakeServer;
    TextAutoGenerateTextMcpProtocolCore::McpServerManager serverManager;
    auto server = fakeServer.mcpServer(u"foo"_s);
    auto settings = server.settings();
    settings.setServerUrl(QUrl(u"http://127.0.0.1:1/mcp"_s));
    server.setSettings(settings);
    serverManager.mcpServerModel()->addMcpServer(server);
    TextAutoGenerateMcpToolsManager manager(&serverManager);
    manager.connectServer(server.identifier());
    QTRY_COMPARE(manager.status(server.identifier()), TextAutoGenerateMcpToolsManager::Status::Error);
    const QPointer<QObject> failedClient(manager.client(server.identifier()));
    QVERIFY(failedClient);

    // WHEN
    manager.connectServer(server.identifier());

    // THEN
    QCOMPARE(manager.status(server.identifier()), TextAutoGenerateMcpToolsManager::Status::Connecting);
    QTRY_VERIFY(!failedClient);
}

void TextAutoGenerateMcpToolsManagerTest::shouldStopModifiedServerBeforeRestartingIt()
{
    const QString shell = QStandardPaths::findExecutable(u"sh"_s);
    if (shell.isEmpty()) {
        QSKIP("sh is needed to run a local server");
    }

    // GIVEN a local server which creates a file when it starts and another one when it stops
    const QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QFile script(dir.filePath(u"server.sh"_s));
    QVERIFY(script.open(QIODevice::WriteOnly));
    script.write("cd \"$(dirname \"$0\")\"\ntouch started\ncat > /dev/null\ntouch stopped\n");
    script.close();
    TextAutoGenerateTextMcpProtocolCore::McpProtocolSettings settings;
    settings.setCommand(shell);
    settings.setArguments(script.fileName());
    TextAutoGenerateTextMcpProtocolCore::McpServer server;
    server.setName(u"foo"_s);
    server.createUniqueIdentifier();
    server.setTransportType(TextAutoGenerateTextMcpProtocolCore::McpProtocolPlugin::TransportType::Stdio);
    server.setSettings(settings);
    TextAutoGenerateTextMcpProtocolCore::McpServerManager serverManager;
    serverManager.mcpServerModel()->setMcpServers({server});
    TextAutoGenerateMcpToolsManager manager(&serverManager);
    manager.connectServer(server.identifier());
    QTRY_VERIFY(QFile::exists(dir.filePath(u"started"_s)));

    // WHEN
    settings.setArguments(script.fileName() + u" modified"_s);
    server.setSettings(settings);
    serverManager.mcpServerModel()->setMcpServers({server});

    // THEN
    QVERIFY(QFile::exists(dir.filePath(u"stopped"_s)));
}

void TextAutoGenerateMcpToolsManagerTest::shouldDisconnectWhenServerIsDisabled()
{
    FakeMcpServer fakeServer;
    TextAutoGenerateTextMcpProtocolCore::McpServerManager serverManager;
    const auto server = fakeServer.mcpServer(u"foo"_s);
    serverManager.mcpServerModel()->addMcpServer(server);
    TextAutoGenerateMcpToolsManager manager(&serverManager);
    manager.connectServer(server.identifier());
    QTRY_COMPARE(manager.tools(server.identifier()).count(), 2);

    QSignalSpy toolsChangedSpy(&manager, &TextAutoGenerateMcpToolsManager::toolsChanged);
    auto model = serverManager.mcpServerModel();
    QVERIFY(model->setData(model->index(0), Qt::Unchecked, Qt::CheckStateRole));
    QCOMPARE(toolsChangedSpy.count(), 1);
    QCOMPARE(manager.status(server.identifier()), TextAutoGenerateMcpToolsManager::Status::Disconnected);
    QVERIFY(manager.tools(server.identifier()).isEmpty());
    QVERIFY(!manager.client(server.identifier()));
    // Session is closed
    QTRY_COMPARE(fakeServer.server.requests("DELETE").count(), 1);
}

void TextAutoGenerateMcpToolsManagerTest::shouldRefreshToolsWhenListChanged()
{
    FakeMcpServer fakeServer;
    TextAutoGenerateTextMcpProtocolCore::McpServerManager serverManager;
    const auto server = fakeServer.mcpServer(u"foo"_s);
    serverManager.mcpServerModel()->addMcpServer(server);
    TextAutoGenerateMcpToolsManager manager(&serverManager);
    manager.connectServer(server.identifier());
    QTRY_COMPARE(manager.tools(server.identifier()).count(), 2);
    QTRY_VERIFY(fakeServer.eventStream);

    fakeServer.tools.append(tool(u"new_tool"_s));
    const QJsonObject notification{{"jsonrpc"_L1, u"2.0"_s}, {"method"_L1, u"notifications/tools/list_changed"_s}};
    FakeMcpHttpServer::sendEvents(fakeServer.eventStream, FakeMcpHttpServer::jsonEvent(notification));
    QTRY_COMPARE(manager.tools(server.identifier()).count(), 3);
    QCOMPARE(manager.tools(server.identifier()).at(2).exposedName, "foo__new_tool"_ba);
}

void TextAutoGenerateMcpToolsManagerTest::shouldFilterAllowedTools()
{
    FakeMcpServer fakeServer;
    TextAutoGenerateTextMcpProtocolCore::McpServerManager serverManager;
    auto server = fakeServer.mcpServer(u"foo"_s);
    serverManager.mcpServerModel()->addMcpServer(server);
    TextAutoGenerateMcpToolsManager manager(&serverManager);
    manager.connectServer(server.identifier());
    QTRY_COMPARE(manager.tools(server.identifier()).count(), 2);
    auto client = manager.client(server.identifier());
    QVERIFY(client);

    // Only allowed tools changed: connection is kept
    QSignalSpy toolsChangedSpy(&manager, &TextAutoGenerateMcpToolsManager::toolsChanged);
    server.setFilterTools(true);
    server.setAllowedTools({u"weather"_s});
    serverManager.mcpServerModel()->editMcpServer(server);
    QCOMPARE(toolsChangedSpy.count(), 1);
    QCOMPARE(manager.status(server.identifier()), TextAutoGenerateMcpToolsManager::Status::Connected);
    QCOMPARE(manager.client(server.identifier()), client);

    const auto tools = manager.tools(server.identifier());
    QCOMPARE(tools.count(), 1);
    QCOMPARE(tools.at(0).name, u"weather"_s);
    QCOMPARE(manager.allTools(server.identifier()).count(), 2);
    QCOMPARE(manager.toolsMetaData({server.identifier()}).count(), 1);
    QCOMPARE(manager.selectedTools({TextAutoGenerateMcpToolsManager::toolIdentifier(server.identifier())}).count(), 1);
    // Tool not allowed can't be called
    QVERIFY(manager.tool("foo__weather"_ba).has_value());
    QVERIFY(!manager.tool("foo__get_time"_ba).has_value());
    QVERIFY(!manager.tool("get_time"_ba).has_value());

    // Tools are not filtered anymore
    server.setFilterTools(false);
    serverManager.mcpServerModel()->editMcpServer(server);
    QCOMPARE(manager.tools(server.identifier()).count(), 2);
    QVERIFY(manager.tool("foo__get_time"_ba).has_value());
}

void TextAutoGenerateMcpToolsManagerTest::shouldCreateUniqueNames()
{
    FakeMcpServer fakeServer;
    TextAutoGenerateTextMcpProtocolCore::McpServerManager serverManager;
    // Same name for two servers
    const auto first = fakeServer.mcpServer(u"foo"_s);
    const auto second = fakeServer.mcpServer(u"foo"_s);
    serverManager.mcpServerModel()->addMcpServer(first);
    serverManager.mcpServerModel()->addMcpServer(second);
    TextAutoGenerateMcpToolsManager manager(&serverManager);
    manager.connectServer(first.identifier());
    QTRY_COMPARE(manager.tools(first.identifier()).count(), 2);
    manager.connectServer(second.identifier());
    QTRY_COMPARE(manager.tools(second.identifier()).count(), 2);

    QSet<QByteArray> names;
    for (const auto &identifier : {first.identifier(), second.identifier()}) {
        for (const auto &t : manager.tools(identifier)) {
            QVERIFY(t.exposedName.size() <= 64);
            names.insert(t.exposedName);
        }
    }
    QCOMPARE(names.count(), 4);
    // Tool name without server prefix is ambiguous
    QVERIFY(!manager.tool("weather"_ba).has_value());
}

void TextAutoGenerateMcpToolsManagerTest::shouldConvertToolIdentifiers()
{
    QCOMPARE(TextAutoGenerateMcpToolsManager::toolIdentifier("abc"_ba), "mcp:abc"_ba);
    QVERIFY(TextAutoGenerateMcpToolsManager::isMcpToolIdentifier("mcp:abc"_ba));
    QVERIFY(!TextAutoGenerateMcpToolsManager::isMcpToolIdentifier("example_tool"_ba));
    QCOMPARE(TextAutoGenerateMcpToolsManager::serverIdentifier("mcp:abc"_ba), "abc"_ba);
    QVERIFY(TextAutoGenerateMcpToolsManager::serverIdentifier("example_tool"_ba).isEmpty());
    QCOMPARE(TextAutoGenerateMcpToolsManager::serverIdentifiers({"example_tool"_ba, "mcp:a"_ba, "mcp:b"_ba}), QList<QByteArray>({"a"_ba, "b"_ba}));

    // One tool of server
    QCOMPARE(TextAutoGenerateMcpToolsManager::toolIdentifier("abc"_ba, u"get time"_s), "mcp:abc/get time"_ba);
    QVERIFY(TextAutoGenerateMcpToolsManager::toolName("mcp:abc"_ba).isEmpty());
    QVERIFY(TextAutoGenerateMcpToolsManager::toolName("example_tool"_ba).isEmpty());
    QCOMPARE(TextAutoGenerateMcpToolsManager::toolName("mcp:abc/get time"_ba), u"get time"_s);
    QCOMPARE(TextAutoGenerateMcpToolsManager::serverIdentifier("mcp:abc/get time"_ba), "abc"_ba);
    // Tool name can contain '/'
    QCOMPARE(TextAutoGenerateMcpToolsManager::toolName("mcp:abc/a/b"_ba), u"a/b"_s);
    QCOMPARE(TextAutoGenerateMcpToolsManager::serverIdentifier("mcp:abc/a/b"_ba), "abc"_ba);
    // No duplicate server
    QCOMPARE(TextAutoGenerateMcpToolsManager::serverIdentifiers({"mcp:a/x"_ba, "mcp:a/y"_ba, "mcp:b"_ba}), QList<QByteArray>({"a"_ba, "b"_ba}));
}

void TextAutoGenerateMcpToolsManagerTest::shouldSelectTools()
{
    FakeMcpServer fakeServer;
    TextAutoGenerateTextMcpProtocolCore::McpServerManager serverManager;
    const auto server = fakeServer.mcpServer(u"foo"_s);
    serverManager.mcpServerModel()->addMcpServer(server);
    TextAutoGenerateMcpToolsManager manager(&serverManager);
    manager.connectServer(server.identifier());
    QTRY_COMPARE(manager.tools(server.identifier()).count(), 2);

    const QByteArray allTools = TextAutoGenerateMcpToolsManager::toolIdentifier(server.identifier());
    const QByteArray getTime = TextAutoGenerateMcpToolsManager::toolIdentifier(server.identifier(), u"get time"_s);
    QCOMPARE(manager.selectedTools({allTools}).count(), 2);
    QVERIFY(manager.selectedTools({"example_tool"_ba}).isEmpty());

    const auto selected = manager.selectedTools({"example_tool"_ba, getTime});
    QCOMPARE(selected.count(), 1);
    QCOMPARE(selected.at(0).name, u"get time"_s);
    QVERIFY(TextAutoGenerateMcpToolsManager::isToolSelected(selected.at(0), {getTime}));
    QVERIFY(TextAutoGenerateMcpToolsManager::isToolSelected(selected.at(0), {allTools}));
    QVERIFY(!TextAutoGenerateMcpToolsManager::isToolSelected(selected.at(0), {"example_tool"_ba}));
    // Tool selected twice is used once
    QCOMPARE(manager.selectedTools({allTools, getTime}).count(), 2);

    const QJsonObject function = TextAutoGenerateMcpToolsManager::toolMetaData(selected.at(0)).value("function"_L1).toObject();
    QCOMPARE(function.value("name"_L1).toString(), u"foo__get_time"_s);
}

void TextAutoGenerateMcpToolsManagerTest::shouldPrepareServers()
{
    FakeMcpServer fakeServer;
    TextAutoGenerateTextMcpProtocolCore::McpServerManager serverManager;
    const auto server = fakeServer.mcpServer(u"foo"_s);
    serverManager.mcpServerModel()->addMcpServer(server);
    TextAutoGenerateMcpToolsManager manager(&serverManager);
    QObject context;
    int callbackCount = 0;
    int toolCount = -1;
    manager.prepareServers({server.identifier()}, &context, [&]() {
        ++callbackCount;
        toolCount = manager.tools(server.identifier()).count();
    });
    // Tools are not loaded yet
    QCOMPARE(callbackCount, 0);
    QTRY_COMPARE(callbackCount, 1);
    // Callback is called when tools are loaded
    QCOMPARE(toolCount, 2);
    QVERIFY(manager.isReady(server.identifier()));

    // Already ready: called directly
    manager.prepareServers({server.identifier()}, &context, [&]() {
        ++callbackCount;
    });
    QCOMPARE(callbackCount, 2);
    QTest::qWait(50);
    QCOMPARE(callbackCount, 2);
}

void TextAutoGenerateMcpToolsManagerTest::shouldPrepareInvalidServer()
{
    TextAutoGenerateTextMcpProtocolCore::McpServerManager serverManager;
    TextAutoGenerateMcpToolsManager manager(&serverManager);
    QObject context;
    int callbackCount = 0;
    // Error: nothing to wait
    manager.prepareServers({"unknown"_ba}, &context, [&]() {
        ++callbackCount;
    });
    QCOMPARE(callbackCount, 1);
}

void TextAutoGenerateMcpToolsManagerTest::shouldNotCallCallbackWhenContextIsDeleted()
{
    FakeMcpServer fakeServer;
    TextAutoGenerateTextMcpProtocolCore::McpServerManager serverManager;
    const auto server = fakeServer.mcpServer(u"foo"_s);
    serverManager.mcpServerModel()->addMcpServer(server);
    TextAutoGenerateMcpToolsManager manager(&serverManager);
    auto context = new QObject;
    int callbackCount = 0;
    manager.prepareServers({server.identifier()}, context, [&]() {
        ++callbackCount;
    });
    delete context;
    QTRY_VERIFY(manager.isReady(server.identifier()));
    QTest::qWait(50);
    QCOMPARE(callbackCount, 0);
}

void TextAutoGenerateMcpToolsManagerTest::shouldCallCallbackAfterTimeout()
{
    // Server never answers
    FakeMcpHttpServer silentServer;
    silentServer.setHandler([](const FakeMcpHttpServer::Request &, QTcpSocket *) { });
    TextAutoGenerateTextMcpProtocolCore::McpServerManager serverManager;
    TextAutoGenerateTextMcpProtocolCore::McpServer server;
    server.setName(u"silent"_s);
    server.createUniqueIdentifier();
    server.setTransportType(TextAutoGenerateTextMcpProtocolCore::McpProtocolPlugin::TransportType::StreamableHttp);
    TextAutoGenerateTextMcpProtocolCore::McpProtocolSettings settings;
    settings.setServerUrl(silentServer.url(u"/mcp"_s));
    server.setSettings(settings);
    serverManager.mcpServerModel()->addMcpServer(server);
    TextAutoGenerateMcpToolsManager manager(&serverManager);
    QObject context;
    int callbackCount = 0;
    manager.prepareServers(
        {server.identifier()},
        &context,
        [&]() {
            ++callbackCount;
        },
        std::chrono::milliseconds(200));
    QTRY_COMPARE(callbackCount, 1);
    QCOMPARE(manager.status(server.identifier()), TextAutoGenerateMcpToolsManager::Status::Connecting);
}

void TextAutoGenerateMcpToolsManagerTest::shouldAnswerElicitationRequest()
{
    {
        // Not announced without handler
        FakeMcpServer fakeServer;
        TextAutoGenerateTextMcpProtocolCore::McpServerManager serverManager;
        const auto server = fakeServer.mcpServer(u"foo"_s);
        serverManager.mcpServerModel()->addMcpServer(server);
        TextAutoGenerateMcpToolsManager manager(&serverManager);
        manager.connectServer(server.identifier());
        QTRY_COMPARE(manager.tools(server.identifier()).count(), 2);
        const QJsonObject initialize = fakeServer.firstRequest(u"initialize"_s);
        QCOMPARE(initialize.value("method"_L1).toString(), u"initialize"_s);
        QVERIFY(!initialize.value("params"_L1).toObject().value("capabilities"_L1).toObject().contains("elicitation"_L1));
    }
    FakeMcpServer fakeServer;
    TextAutoGenerateTextMcpProtocolCore::McpServerManager serverManager;
    const auto server = fakeServer.mcpServer(u"foo"_s);
    serverManager.mcpServerModel()->addMcpServer(server);
    TextAutoGenerateMcpToolsManager manager(&serverManager);
    QList<TextAutoGenerateMcpToolsManager::ElicitationInfo> infos;
    manager.setElicitationHandler([&infos](const TextAutoGenerateMcpToolsManager::ElicitationInfo &info,
                                           const std::function<void(const TextAutoGenerateTextMcpProtocolCore::McpProtocolElicitResult &)> &answer) {
        infos.append(info);
        TextAutoGenerateTextMcpProtocolCore::McpProtocolElicitResult result;
        result.setAction(TextAutoGenerateTextMcpProtocolCore::McpProtocolElicitResult::Action::Accept);
        answer(result);
    });
    manager.connectServer(server.identifier());
    QTRY_COMPARE(manager.tools(server.identifier()).count(), 2);
    const QJsonObject initialize = fakeServer.firstRequest(u"initialize"_s);
    QVERIFY(initialize.value("params"_L1).toObject().value("capabilities"_L1).toObject().contains("elicitation"_L1));
    QTRY_VERIFY(fakeServer.eventStream);
    // Request is sent while a tool of server is called for chat
    manager.addToolCallInProgress(server.identifier(), "chat-1"_ba);

    const QJsonObject elicit{{"jsonrpc"_L1, u"2.0"_s},
                             {"id"_L1, u"srv-1"_s},
                             {"method"_L1, u"elicitation/create"_s},
                             {"params"_L1,
                              QJsonObject{{"mode"_L1, u"form"_s},
                                          {"message"_L1, u"Name?"_s},
                                          {"requestedSchema"_L1, QJsonObject{{"type"_L1, u"object"_s}, {"properties"_L1, QJsonObject{}}}}}}};
    FakeMcpHttpServer::sendEvents(fakeServer.eventStream, FakeMcpHttpServer::jsonEvent(elicit));
    QTRY_COMPARE(infos.count(), 1);
    QCOMPARE(infos.at(0).serverName, u"foo"_s);
    QCOMPARE(infos.at(0).chatId, "chat-1"_ba);
    manager.removeToolCallInProgress(server.identifier(), "chat-1"_ba);
    QJsonObject response;
    QTRY_VERIFY([&]() {
        for (const auto &obj : std::as_const(fakeServer.receivedRequests)) {
            if (!obj.contains("method"_L1) && obj.value("id"_L1).toString() == u"srv-1"_s) {
                response = obj;
                return true;
            }
        }
        return false;
    }());
    QCOMPARE(response.value("result"_L1).toObject().value("action"_L1).toString(), u"accept"_s);
}

void TextAutoGenerateMcpToolsManagerTest::shouldAssociateToolCallsInProgressToChat()
{
    TextAutoGenerateTextMcpProtocolCore::McpServerManager serverManager;
    TextAutoGenerateMcpToolsManager manager(&serverManager);
    QVERIFY(manager.chatIdOfToolCallInProgress("server"_ba).isEmpty());

    manager.addToolCallInProgress("server"_ba, "chat-1"_ba);
    manager.addToolCallInProgress("server"_ba, "chat-1"_ba);
    QCOMPARE(manager.chatIdOfToolCallInProgress("server"_ba), "chat-1"_ba);
    QVERIFY(manager.chatIdOfToolCallInProgress("other"_ba).isEmpty());

    // Chat is unknown when tools of server are called for several chats
    manager.addToolCallInProgress("server"_ba, "chat-2"_ba);
    QVERIFY(manager.chatIdOfToolCallInProgress("server"_ba).isEmpty());
    manager.removeToolCallInProgress("server"_ba, "chat-2"_ba);
    QCOMPARE(manager.chatIdOfToolCallInProgress("server"_ba), "chat-1"_ba);

    // One call of chat-1 is still in progress
    manager.removeToolCallInProgress("server"_ba, "chat-1"_ba);
    QCOMPARE(manager.chatIdOfToolCallInProgress("server"_ba), "chat-1"_ba);
    manager.removeToolCallInProgress("server"_ba, "chat-1"_ba);
    QVERIFY(manager.chatIdOfToolCallInProgress("server"_ba).isEmpty());
    // Removing an unknown call is ignored
    manager.removeToolCallInProgress("server"_ba, "chat-1"_ba);
}

void TextAutoGenerateMcpToolsManagerTest::shouldAnswerSamplingRequest()
{
    {
        // Not announced without handler
        FakeMcpServer fakeServer;
        TextAutoGenerateTextMcpProtocolCore::McpServerManager serverManager;
        const auto server = fakeServer.mcpServer(u"foo"_s);
        serverManager.mcpServerModel()->addMcpServer(server);
        TextAutoGenerateMcpToolsManager manager(&serverManager);
        manager.connectServer(server.identifier());
        QTRY_COMPARE(manager.tools(server.identifier()).count(), 2);
        const QJsonObject initialize = fakeServer.firstRequest(u"initialize"_s);
        QVERIFY(!initialize.value("params"_L1).toObject().value("capabilities"_L1).toObject().contains("sampling"_L1));
    }
    FakeMcpServer fakeServer;
    TextAutoGenerateTextMcpProtocolCore::McpServerManager serverManager;
    const auto server = fakeServer.mcpServer(u"foo"_s);
    serverManager.mcpServerModel()->addMcpServer(server);
    TextAutoGenerateMcpToolsManager manager(&serverManager);
    QList<TextAutoGenerateMcpToolsManager::SamplingInfo> infos;
    bool accept = false;
    manager.setSamplingHandler([&infos, &accept](const TextAutoGenerateMcpToolsManager::SamplingInfo &info, const std::function<void(bool)> &answer) {
        infos.append(info);
        answer(accept);
    });
    // No LLM
    manager.setPluginProvider([]() {
        return nullptr;
    });
    manager.connectServer(server.identifier());
    QTRY_COMPARE(manager.tools(server.identifier()).count(), 2);
    const QJsonObject initialize = fakeServer.firstRequest(u"initialize"_s);
    QVERIFY(initialize.value("params"_L1).toObject().value("capabilities"_L1).toObject().contains("sampling"_L1));
    QTRY_VERIFY(fakeServer.eventStream);

    const auto sendSamplingRequest = [&fakeServer](const QString &id) {
        const QJsonObject message{{"role"_L1, u"user"_s}, {"content"_L1, QJsonObject{{"type"_L1, u"text"_s}, {"text"_L1, u"Hello"_s}}}};
        const QJsonObject request{{"jsonrpc"_L1, u"2.0"_s},
                                  {"id"_L1, id},
                                  {"method"_L1, u"sampling/createMessage"_s},
                                  {"params"_L1, QJsonObject{{"messages"_L1, QJsonArray{message}}, {"maxTokens"_L1, 100}}}};
        FakeMcpHttpServer::sendEvents(fakeServer.eventStream, FakeMcpHttpServer::jsonEvent(request));
    };
    const auto response = [&fakeServer](const QString &id) {
        for (const auto &obj : std::as_const(fakeServer.receivedRequests)) {
            if (!obj.contains("method"_L1) && obj.value("id"_L1).toString() == id) {
                return obj;
            }
        }
        return QJsonObject();
    };

    // User rejects request
    sendSamplingRequest(u"srv-1"_s);
    QTRY_COMPARE(infos.count(), 1);
    QCOMPARE(infos.at(0).serverName, u"foo"_s);
    QCOMPARE(infos.at(0).request.params().messages().count(), 1);
    // No tool of server is called
    QVERIFY(infos.at(0).chatId.isEmpty());
    QTRY_VERIFY(!response(u"srv-1"_s).isEmpty());
    QCOMPARE(response(u"srv-1"_s).value("error"_L1).toObject().value("code"_L1).toInt(), -1);

    // User accepts but there is no LLM
    accept = true;
    sendSamplingRequest(u"srv-2"_s);
    QTRY_COMPARE(infos.count(), 2);
    QTRY_VERIFY(!response(u"srv-2"_s).isEmpty());
    QVERIFY(response(u"srv-2"_s).contains("error"_L1));
    QVERIFY(!response(u"srv-2"_s).value("error"_L1).toObject().value("message"_L1).toString().isEmpty());
}

void TextAutoGenerateMcpToolsManagerTest::shouldConvertToRoots()
{
    QVERIFY(TextAutoGenerateMcpToolsManager::convertToRoots({}).isEmpty());
    const auto roots = TextAutoGenerateMcpToolsManager::convertToRoots({u"/home/user/project/"_s, u"  "_s, u"/"_s});
    QCOMPARE(roots.count(), 2);
    QCOMPARE(roots.at(0).uri(), u"file:///home/user/project"_s);
    QCOMPARE(roots.at(0).name(), u"project"_s);
    QCOMPARE(roots.at(1).uri(), u"file:///"_s);
    QVERIFY(!roots.at(1).name().has_value());
}

void TextAutoGenerateMcpToolsManagerTest::shouldAnswerRootsList()
{
    {
        // Not announced without roots
        FakeMcpServer fakeServer;
        TextAutoGenerateTextMcpProtocolCore::McpServerManager serverManager;
        const auto server = fakeServer.mcpServer(u"foo"_s);
        serverManager.mcpServerModel()->addMcpServer(server);
        TextAutoGenerateMcpToolsManager manager(&serverManager);
        manager.connectServer(server.identifier());
        QTRY_COMPARE(manager.tools(server.identifier()).count(), 2);
        const QJsonObject initialize = fakeServer.firstRequest(u"initialize"_s);
        QVERIFY(!initialize.value("params"_L1).toObject().value("capabilities"_L1).toObject().contains("roots"_L1));
    }
    FakeMcpServer fakeServer;
    TextAutoGenerateTextMcpProtocolCore::McpServerManager serverManager;
    auto server = fakeServer.mcpServer(u"foo"_s);
    auto settings = server.settings();
    settings.setRoots({u"/home/user/project"_s});
    server.setSettings(settings);
    serverManager.mcpServerModel()->addMcpServer(server);
    TextAutoGenerateMcpToolsManager manager(&serverManager);
    manager.connectServer(server.identifier());
    QTRY_COMPARE(manager.tools(server.identifier()).count(), 2);
    const QJsonObject initialize = fakeServer.firstRequest(u"initialize"_s);
    QVERIFY(initialize.value("params"_L1).toObject().value("capabilities"_L1).toObject().contains("roots"_L1));
    QTRY_VERIFY(fakeServer.eventStream);

    const QJsonObject rootsRequest{{"jsonrpc"_L1, u"2.0"_s}, {"id"_L1, u"srv-1"_s}, {"method"_L1, u"roots/list"_s}};
    FakeMcpHttpServer::sendEvents(fakeServer.eventStream, FakeMcpHttpServer::jsonEvent(rootsRequest));
    QJsonObject response;
    QTRY_VERIFY([&]() {
        for (const auto &obj : std::as_const(fakeServer.receivedRequests)) {
            if (!obj.contains("method"_L1) && obj.value("id"_L1).toString() == u"srv-1"_s) {
                response = obj;
                return true;
            }
        }
        return false;
    }());
    const QJsonArray roots = response.value("result"_L1).toObject().value("roots"_L1).toArray();
    QCOMPARE(roots.count(), 1);
    QCOMPARE(roots.at(0).toObject().value("uri"_L1).toString(), u"file:///home/user/project"_s);
}

#include "moc_textautogeneratemcptoolsmanagertest.cpp"
