/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "mcpprotocolclientprotocolmanagertest.h"
#include "fakemcphttpserver.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QPointer>
#include <QSignalSpy>
#include <QTcpSocket>
#include <QTest>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolCallToolResult>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolClientProtocolManager>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolCompleteRequestParams>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolCompleteResult>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolCreateMessageRequest>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolCreateMessageResult>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolDetailedTask>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolElicitRequest>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolElicitRequestURLParams>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolElicitResult>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolGetPromptResult>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolLoggingMessageNotificationParams>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolProgressNotificationParams>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolPromptReference>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolReadResourceResult>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolTextContent>
using namespace Qt::Literals::StringLiterals;
using TextAutoGenerateTextMcpProtocolCore::McpProtocolClientProtocolManager;
QTEST_GUILESS_MAIN(McpProtocolClientProtocolManagerTest)

namespace
{
QJsonObject result(const QJsonValue &id, const QJsonObject &result = {})
{
    return QJsonObject{{"jsonrpc"_L1, u"2.0"_s}, {"id"_L1, id}, {"result"_L1, result}};
}

void sendJson(QTcpSocket *socket, const QJsonObject &obj)
{
    FakeMcpHttpServer::sendResponse(socket, 200, "application/json", QJsonDocument(obj).toJson(QJsonDocument::Compact));
}

// Simple server: initialize with \a protocolVersion, other requests are handled by \a handler
FakeMcpHttpServer::Handler createHandler(
    const QString &protocolVersion = u"2025-11-25"_s,
    const std::function<void(const QJsonObject &, QTcpSocket *)> &handler =
        [](const QJsonObject &obj, QTcpSocket *socket) {
            sendJson(socket, result(obj.value("id"_L1), QJsonObject{{"tools"_L1, QJsonArray{}}}));
        },
    const QJsonObject &capabilities = QJsonObject{{"tools"_L1, QJsonObject{}}})
{
    return [protocolVersion, handler, capabilities](const FakeMcpHttpServer::Request &request, QTcpSocket *socket) {
        if (request.method != "POST") {
            FakeMcpHttpServer::sendResponse(socket, 405);
            return;
        }
        const QJsonObject obj = request.json();
        const QString method = obj.value("method"_L1).toString();
        if (method == "server/discover"_L1) {
            // Server using protocol 2025-11-25: method not supported
            sendJson(socket,
                     QJsonObject{{"jsonrpc"_L1, u"2.0"_s},
                                 {"id"_L1, obj.value("id"_L1)},
                                 {"error"_L1, QJsonObject{{"code"_L1, -32601}, {"message"_L1, u"Method not found"_s}}}});
        } else if (method == "initialize"_L1) {
            sendJson(socket,
                     result(obj.value("id"_L1),
                            QJsonObject{{"protocolVersion"_L1, protocolVersion},
                                        {"capabilities"_L1, capabilities},
                                        {"serverInfo"_L1, QJsonObject{{"name"_L1, u"fake"_s}, {"version"_L1, u"1"_s}}}}));
        } else if (!obj.contains("id"_L1) || !obj.contains("method"_L1)) {
            // Notification or response
            FakeMcpHttpServer::sendResponse(socket, 202);
        } else {
            handler(obj, socket);
        }
    };
}

// Server using protocol 2025-11-25, "server/discover" is handled by \a discover
FakeMcpHttpServer::Handler createDiscoverHandler(const std::function<void(const QJsonObject &, QTcpSocket *)> &discover)
{
    const FakeMcpHttpServer::Handler handler = createHandler();
    return [handler, discover](const FakeMcpHttpServer::Request &request, QTcpSocket *socket) {
        if (request.method == "POST" && request.json().value("method"_L1).toString() == "server/discover"_L1) {
            discover(request.json(), socket);
            return;
        }
        handler(request, socket);
    };
}

QJsonObject discoverResult(const QStringList &versions, const QJsonObject &capabilities = QJsonObject{{"tools"_L1, QJsonObject{}}})
{
    return QJsonObject{{"supportedVersions"_L1, QJsonArray::fromStringList(versions)},
                       {"capabilities"_L1, capabilities},
                       {"ttlMs"_L1, 1000},
                       {"cacheScope"_L1, u"public"_s},
                       {"resultType"_L1, u"complete"_s}};
}

// Stateless server (protocol 2026-07-28) with \a capabilities: "subscriptions/listen" streams stay open,
// they are stored in \a listenSockets.
// Stateless server (protocol 2026-07-28): tools/call is answered by \a callTool
FakeMcpHttpServer::Handler createStatelessHandler(const std::function<void(const QJsonObject &, QTcpSocket *)> &callTool)
{
    const FakeMcpHttpServer::Handler handler = createHandler();
    return [handler, callTool](const FakeMcpHttpServer::Request &request, QTcpSocket *socket) {
        const QJsonObject obj = request.json();
        const QString method = obj.value("method"_L1).toString();
        if (request.method == "POST" && method == "server/discover"_L1) {
            sendJson(socket, result(obj.value("id"_L1), discoverResult({u"2026-07-28"_s})));
        } else if (request.method == "POST" && method == "tools/call"_L1) {
            callTool(obj, socket);
        } else {
            handler(request, socket);
        }
    };
}

QJsonObject inputRequiredResult(const QJsonObject &inputRequests, const QString &requestState)
{
    QJsonObject result{{"resultType"_L1, u"input_required"_s}, {"requestState"_L1, requestState}};
    if (!inputRequests.isEmpty()) {
        result.insert("inputRequests"_L1, inputRequests);
    }
    return result;
}

// Stateless server with tasks extension: tools/call is answered by \a callTool, tasks/* requests by \a tasks
FakeMcpHttpServer::Handler createTaskHandler(const std::function<void(const QJsonObject &, QTcpSocket *)> &callTool,
                                             const std::function<void(const QJsonObject &, QTcpSocket *)> &tasks)
{
    const FakeMcpHttpServer::Handler handler = createStatelessHandler(callTool);
    return [handler, tasks](const FakeMcpHttpServer::Request &request, QTcpSocket *socket) {
        if (request.method == "POST" && request.json().value("method"_L1).toString().startsWith("tasks/"_L1)) {
            tasks(request.json(), socket);
            return;
        }
        handler(request, socket);
    };
}

// Task "task-1" with \a status and \a fields (result, error, inputRequests…)
QJsonObject taskResult(const QString &status, const QJsonObject &fields = {}, const QString &resultType = u"complete"_s)
{
    QJsonObject task{{"resultType"_L1, resultType},
                     {"taskId"_L1, u"task-1"_s},
                     {"status"_L1, status},
                     {"createdAt"_L1, u"2026-07-28T10:00:00Z"_s},
                     {"lastUpdatedAt"_L1, u"2026-07-28T10:00:00Z"_s},
                     {"ttlMs"_L1, 60000},
                     {"pollIntervalMs"_L1, 50}};
    for (auto it = fields.constBegin(); it != fields.constEnd(); ++it) {
        task.insert(it.key(), it.value());
    }
    return task;
}

// CreateTaskResult: request continues as task "task-1"
QJsonObject createTaskResult()
{
    return taskResult(u"working"_s, {}, u"task"_s);
}

const QJsonObject doneResult{{"content"_L1, QJsonArray{QJsonObject{{"type"_L1, u"text"_s}, {"text"_L1, u"done"_s}}}}, {"isError"_L1, false}};

QList<FakeMcpHttpServer::Request> postedRequests(const FakeMcpHttpServer &server, const QString &method)
{
    QList<FakeMcpHttpServer::Request> requests;
    for (const auto &request : server.requests("POST")) {
        if (request.json().value("method"_L1).toString() == method) {
            requests.append(request);
        }
    }
    return requests;
}

QJsonObject requestClientCapabilities(const QJsonObject &request)
{
    return request.value("params"_L1).toObject().value("_meta"_L1).toObject().value("io.modelcontextprotocol/clientCapabilities"_L1).toObject();
}

const QJsonObject nameElicitation{{"method"_L1, u"elicitation/create"_s},
                                  {"params"_L1,
                                   QJsonObject{{"mode"_L1, u"form"_s},
                                               {"message"_L1, u"Name?"_s},
                                               {"requestedSchema"_L1, QJsonObject{{"type"_L1, u"object"_s}, {"properties"_L1, QJsonObject{}}}}}}};

FakeMcpHttpServer::Handler createListenHandler(const QJsonObject &capabilities, QList<QPointer<QTcpSocket>> *listenSockets)
{
    const FakeMcpHttpServer::Handler handler = createHandler();
    return [handler, capabilities, listenSockets](const FakeMcpHttpServer::Request &request, QTcpSocket *socket) {
        const QJsonObject obj = request.json();
        const QString method = obj.value("method"_L1).toString();
        if (request.method == "POST" && method == "server/discover"_L1) {
            sendJson(socket, result(obj.value("id"_L1), discoverResult({u"2026-07-28"_s}, capabilities)));
        } else if (request.method == "POST" && method == "subscriptions/listen"_L1) {
            listenSockets->append(socket);
            const QJsonObject acknowledged{{"jsonrpc"_L1, u"2.0"_s},
                                           {"method"_L1, u"notifications/subscriptions/acknowledged"_s},
                                           {"params"_L1,
                                            QJsonObject{{"_meta"_L1, QJsonObject{{"io.modelcontextprotocol/subscriptionId"_L1, obj.value("id"_L1)}}},
                                                        {"notifications"_L1, obj.value("params"_L1).toObject().value("notifications"_L1)}}}};
            FakeMcpHttpServer::sendEventStream(socket, FakeMcpHttpServer::jsonEvent(acknowledged), false);
        } else {
            handler(request, socket);
        }
    };
}

QJsonObject listenFilter(const QJsonObject &listenRequest)
{
    return listenRequest.value("params"_L1).toObject().value("notifications"_L1).toObject();
}

// Responses emitted with received() for requests of \a type (notifications are ignored)
QList<QJsonObject> receivedResponses(const QSignalSpy &spy, McpProtocolClientProtocolManager::MethodType type)
{
    QList<QJsonObject> responses;
    for (const QList<QVariant> &args : spy) {
        if (args.at(1).value<McpProtocolClientProtocolManager::MethodType>() == type) {
            responses.append(args.at(0).toJsonObject());
        }
    }
    return responses;
}

bool isClosed(const QPointer<QTcpSocket> &socket)
{
    return !socket || socket->state() == QAbstractSocket::UnconnectedState;
}

TextAutoGenerateTextMcpProtocolCore::McpServer createServer(const FakeMcpHttpServer &fakeServer)
{
    TextAutoGenerateTextMcpProtocolCore::McpServer server;
    server.setName(u"test"_s);
    server.createUniqueIdentifier();
    server.setTransportType(TextAutoGenerateTextMcpProtocolCore::McpProtocolPlugin::TransportType::StreamableHttp);
    TextAutoGenerateTextMcpProtocolCore::McpProtocolSettings settings;
    settings.setServerUrl(fakeServer.url(u"/mcp"_s));
    server.setSettings(settings);
    return server;
}

QList<QJsonObject> postedMessages(const FakeMcpHttpServer &server, const QString &method)
{
    QList<QJsonObject> messages;
    for (const auto &request : server.requests("POST")) {
        if (request.json().value("method"_L1).toString() == method) {
            messages.append(request.json());
        }
    }
    return messages;
}

FakeMcpHttpServer::Handler createElicitationHandler()
{
    return createHandler(u"2025-11-25"_s, [](const QJsonObject &obj, QTcpSocket *socket) {
        // Server asks for user input before response
        const QJsonObject elicit{{"jsonrpc"_L1, u"2.0"_s},
                                 {"id"_L1, u"srv-1"_s},
                                 {"method"_L1, u"elicitation/create"_s},
                                 {"params"_L1,
                                  QJsonObject{{"mode"_L1, u"form"_s},
                                              {"message"_L1, u"Name?"_s},
                                              {"requestedSchema"_L1, QJsonObject{{"type"_L1, u"object"_s}, {"properties"_L1, QJsonObject{}}}}}}};
        FakeMcpHttpServer::sendEventStream(socket, FakeMcpHttpServer::jsonEvent(elicit) + FakeMcpHttpServer::jsonEvent(result(obj.value("id"_L1))));
    });
}

FakeMcpHttpServer::Handler createUrlElicitationHandler()
{
    return createHandler(u"2025-11-25"_s, [](const QJsonObject &obj, QTcpSocket *socket) {
        // Server asks user to open an URL, then informs that interaction is completed
        const QJsonObject elicit{{"jsonrpc"_L1, u"2.0"_s},
                                 {"id"_L1, u"srv-1"_s},
                                 {"method"_L1, u"elicitation/create"_s},
                                 {"params"_L1,
                                  QJsonObject{{"mode"_L1, u"url"_s},
                                              {"elicitationId"_L1, u"elicit-1"_s},
                                              {"message"_L1, u"Please authorize"_s},
                                              {"url"_L1, u"https://example.com/authorize"_s}}}};
        const QJsonObject complete{{"jsonrpc"_L1, u"2.0"_s},
                                   {"method"_L1, u"notifications/elicitation/complete"_s},
                                   {"params"_L1, QJsonObject{{"elicitationId"_L1, u"elicit-1"_s}}}};
        FakeMcpHttpServer::sendEventStream(socket,
                                           FakeMcpHttpServer::jsonEvent(elicit) + FakeMcpHttpServer::jsonEvent(complete)
                                               + FakeMcpHttpServer::jsonEvent(result(obj.value("id"_L1))));
    });
}

FakeMcpHttpServer::Handler createSamplingHandler()
{
    return createHandler(u"2025-11-25"_s, [](const QJsonObject &obj, QTcpSocket *socket) {
        // Server asks for a LLM generation before response
        const QJsonObject message{{"role"_L1, u"user"_s}, {"content"_L1, QJsonObject{{"type"_L1, u"text"_s}, {"text"_L1, u"Hello"_s}}}};
        const QJsonObject sampling{{"jsonrpc"_L1, u"2.0"_s},
                                   {"id"_L1, u"srv-1"_s},
                                   {"method"_L1, u"sampling/createMessage"_s},
                                   {"params"_L1, QJsonObject{{"messages"_L1, QJsonArray{message}}, {"maxTokens"_L1, 100}}}};
        FakeMcpHttpServer::sendEventStream(socket, FakeMcpHttpServer::jsonEvent(sampling) + FakeMcpHttpServer::jsonEvent(result(obj.value("id"_L1))));
    });
}

// Response of client to server request "srv-1"
QJsonObject serverRequestResponse(const FakeMcpHttpServer &server)
{
    for (const auto &request : server.requests("POST")) {
        const QJsonObject obj = request.json();
        if (!obj.contains("method"_L1) && obj.value("id"_L1).toString() == u"srv-1"_s) {
            return obj;
        }
    }
    return {};
}

void initialize(McpProtocolClientProtocolManager &manager)
{
    const QSignalSpy initializedSpy(&manager, &McpProtocolClientProtocolManager::initialized);
    manager.initializeClient();
    QTRY_COMPARE(initializedSpy.count(), 1);
    QVERIFY(manager.isInitialized());
}
}

McpProtocolClientProtocolManagerTest::McpProtocolClientProtocolManagerTest(QObject *parent)
    : QObject{parent}
{
}

void McpProtocolClientProtocolManagerTest::shouldInitializeAndListTools()
{
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createHandler());
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    // Requests are refused before initialize
    QCOMPARE(manager.executeAction(McpProtocolClientProtocolManager::MethodType::ListTools), -1);
    initialize(manager);
    QCOMPARE(manager.initializeResult().protocolVersion(), u"2025-11-25"_s);
    QTRY_COMPARE(postedMessages(fakeServer, u"notifications/initialized"_s).count(), 1);
    const QJsonObject initialize = postedMessages(fakeServer, u"initialize"_s).constFirst();
    QCOMPARE(initialize.value("params"_L1).toObject().value("protocolVersion"_L1).toString(), u"2025-11-25"_s);
    QVERIFY(!initialize.value("params"_L1).toObject().value("clientInfo"_L1).toObject().value("name"_L1).toString().isEmpty());

    const QSignalSpy receivedSpy(&manager, &McpProtocolClientProtocolManager::received);
    const qint64 identifier = manager.executeAction(McpProtocolClientProtocolManager::MethodType::ListTools);
    QVERIFY(identifier > 0);
    QTRY_COMPARE(receivedSpy.count(), 1);
    QCOMPARE(receivedSpy.at(0).at(1).value<McpProtocolClientProtocolManager::MethodType>(), McpProtocolClientProtocolManager::MethodType::ListTools);
    QCOMPARE(receivedSpy.at(0).at(0).toJsonObject().value("id"_L1).toInteger(), identifier);
}

void McpProtocolClientProtocolManagerTest::shouldAnnounceElicitationCapability()
{
    {
        // Not announced by default
        FakeMcpHttpServer fakeServer;
        fakeServer.setHandler(createHandler());
        McpProtocolClientProtocolManager manager(createServer(fakeServer));
        QVERIFY(!manager.elicitationSupported());
        initialize(manager);
        const QJsonObject initialize = postedMessages(fakeServer, u"initialize"_s).constFirst();
        QVERIFY(!initialize.value("params"_L1).toObject().value("capabilities"_L1).toObject().contains("elicitation"_L1));
    }
    {
        FakeMcpHttpServer fakeServer;
        fakeServer.setHandler(createHandler());
        McpProtocolClientProtocolManager manager(createServer(fakeServer));
        manager.setElicitationSupported(true);
        QVERIFY(manager.elicitationSupported());
        initialize(manager);
        const QJsonObject initialize = postedMessages(fakeServer, u"initialize"_s).constFirst();
        const QJsonObject capabilities = initialize.value("params"_L1).toObject().value("capabilities"_L1).toObject();
        QCOMPARE(capabilities.value("elicitation"_L1).toObject(), QJsonObject({{"form"_L1, QJsonObject()}}));
    }
}

void McpProtocolClientProtocolManagerTest::shouldAnswerServerRequests()
{
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createHandler(u"2025-11-25"_s, [](const QJsonObject &obj, QTcpSocket *socket) {
        // Server sends requests before response
        const QJsonObject ping{{"jsonrpc"_L1, u"2.0"_s}, {"id"_L1, u"srv-1"_s}, {"method"_L1, u"ping"_s}};
        const QJsonObject roots{{"jsonrpc"_L1, u"2.0"_s}, {"id"_L1, u"srv-2"_s}, {"method"_L1, u"roots/list"_s}};
        FakeMcpHttpServer::sendEventStream(socket,
                                           FakeMcpHttpServer::jsonEvent(ping) + FakeMcpHttpServer::jsonEvent(roots)
                                               + FakeMcpHttpServer::jsonEvent(result(obj.value("id"_L1))));
    }));
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    initialize(manager);
    manager.executeAction(McpProtocolClientProtocolManager::MethodType::ListTools);
    // Find responses of client
    QList<QJsonObject> responses;
    QTRY_VERIFY([&]() {
        responses.clear();
        for (const auto &request : fakeServer.requests("POST")) {
            const QJsonObject obj = request.json();
            if (!obj.contains("method"_L1)) {
                responses.append(obj);
            }
        }
        return responses.count() == 2;
    }());
    for (const auto &response : std::as_const(responses)) {
        if (response.value("id"_L1).toString() == u"srv-1"_s) {
            QCOMPARE(response.value("result"_L1).toObject(), QJsonObject());
        } else {
            QCOMPARE(response.value("id"_L1).toString(), u"srv-2"_s);
            QCOMPARE(response.value("error"_L1).toObject().value("code"_L1).toInt(), -32601);
        }
    }
}

void McpProtocolClientProtocolManagerTest::shouldAnswerElicitationRequest()
{
    {
        // Declined automatically without receiver
        FakeMcpHttpServer fakeServer;
        fakeServer.setHandler(createElicitationHandler());
        McpProtocolClientProtocolManager manager(createServer(fakeServer));
        manager.setElicitationSupported(true);
        initialize(manager);
        manager.executeAction(McpProtocolClientProtocolManager::MethodType::ListTools);
        QTRY_VERIFY(!serverRequestResponse(fakeServer).isEmpty());
        QCOMPARE(serverRequestResponse(fakeServer).value("result"_L1).toObject().value("action"_L1).toString(), u"decline"_s);
    }
    {
        // Answered by receiver
        FakeMcpHttpServer fakeServer;
        fakeServer.setHandler(createElicitationHandler());
        McpProtocolClientProtocolManager manager(createServer(fakeServer));
        manager.setElicitationSupported(true);
        int requested = 0;
        connect(&manager,
                &McpProtocolClientProtocolManager::elicitationRequested,
                this,
                [&manager, &requested](const TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::RequestId &id,
                                       [[maybe_unused]] const TextAutoGenerateTextMcpProtocolCore::McpProtocolElicitRequest &request) {
                    ++requested;
                    QCOMPARE(std::get<QString>(id), u"srv-1"_s);
                    TextAutoGenerateTextMcpProtocolCore::McpProtocolElicitResult result;
                    result.setAction(TextAutoGenerateTextMcpProtocolCore::McpProtocolElicitResult::Action::Accept);
                    manager.respondToElicitation(id, result);
                });
        initialize(manager);
        manager.executeAction(McpProtocolClientProtocolManager::MethodType::ListTools);
        QTRY_VERIFY(!serverRequestResponse(fakeServer).isEmpty());
        QCOMPARE(requested, 1);
        QCOMPARE(serverRequestResponse(fakeServer).value("result"_L1).toObject().value("action"_L1).toString(), u"accept"_s);
    }
}

void McpProtocolClientProtocolManagerTest::shouldRejectDuplicatedElicitationId()
{
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createHandler(u"2025-11-25"_s, [](const QJsonObject &obj, QTcpSocket *socket) {
        // Server sends twice the same request id
        const QJsonObject elicit{{"jsonrpc"_L1, u"2.0"_s},
                                 {"id"_L1, u"srv-1"_s},
                                 {"method"_L1, u"elicitation/create"_s},
                                 {"params"_L1,
                                  QJsonObject{{"mode"_L1, u"form"_s},
                                              {"message"_L1, u"Name?"_s},
                                              {"requestedSchema"_L1, QJsonObject{{"type"_L1, u"object"_s}, {"properties"_L1, QJsonObject{}}}}}}};
        FakeMcpHttpServer::sendEventStream(socket,
                                           FakeMcpHttpServer::jsonEvent(elicit) + FakeMcpHttpServer::jsonEvent(elicit)
                                               + FakeMcpHttpServer::jsonEvent(result(obj.value("id"_L1))));
    }));
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    manager.setElicitationSupported(true);
    // User doesn't answer: first request stays pending
    const QSignalSpy elicitationSpy(&manager, &McpProtocolClientProtocolManager::elicitationRequested);
    initialize(manager);
    manager.executeAction(McpProtocolClientProtocolManager::MethodType::ListTools);
    QTRY_VERIFY(!serverRequestResponse(fakeServer).isEmpty());
    QCOMPARE(serverRequestResponse(fakeServer).value("error"_L1).toObject().value("code"_L1).toInt(), -32600);
    QCOMPARE(elicitationSpy.count(), 1);
}

void McpProtocolClientProtocolManagerTest::shouldAnnounceUrlElicitationCapability()
{
    {
        FakeMcpHttpServer fakeServer;
        fakeServer.setHandler(createHandler());
        McpProtocolClientProtocolManager manager(createServer(fakeServer));
        QVERIFY(!manager.urlElicitationSupported());
        manager.setUrlElicitationSupported(true);
        QVERIFY(manager.urlElicitationSupported());
        initialize(manager);
        const QJsonObject initialize = postedMessages(fakeServer, u"initialize"_s).constFirst();
        const QJsonObject capabilities = initialize.value("params"_L1).toObject().value("capabilities"_L1).toObject();
        QCOMPARE(capabilities.value("elicitation"_L1).toObject(), QJsonObject({{"url"_L1, QJsonObject()}}));
    }
    {
        FakeMcpHttpServer fakeServer;
        fakeServer.setHandler(createHandler());
        McpProtocolClientProtocolManager manager(createServer(fakeServer));
        manager.setElicitationSupported(true);
        manager.setUrlElicitationSupported(true);
        initialize(manager);
        const QJsonObject initialize = postedMessages(fakeServer, u"initialize"_s).constFirst();
        const QJsonObject capabilities = initialize.value("params"_L1).toObject().value("capabilities"_L1).toObject();
        QCOMPARE(capabilities.value("elicitation"_L1).toObject(), QJsonObject({{"form"_L1, QJsonObject()}, {"url"_L1, QJsonObject()}}));
    }
}

void McpProtocolClientProtocolManagerTest::shouldAnswerUrlElicitationRequest()
{
    {
        // Url mode not announced: request is rejected
        FakeMcpHttpServer fakeServer;
        fakeServer.setHandler(createUrlElicitationHandler());
        McpProtocolClientProtocolManager manager(createServer(fakeServer));
        manager.setElicitationSupported(true);
        const QSignalSpy elicitationSpy(&manager, &McpProtocolClientProtocolManager::elicitationRequested);
        const QSignalSpy completedSpy(&manager, &McpProtocolClientProtocolManager::elicitationCompleted);
        initialize(manager);
        manager.executeAction(McpProtocolClientProtocolManager::MethodType::ListTools);
        QTRY_VERIFY(!serverRequestResponse(fakeServer).isEmpty());
        QCOMPARE(serverRequestResponse(fakeServer).value("error"_L1).toObject().value("code"_L1).toInt(), -32602);
        QCOMPARE(elicitationSpy.count(), 0);
        QCOMPARE(completedSpy.count(), 0);
    }
    {
        FakeMcpHttpServer fakeServer;
        fakeServer.setHandler(createUrlElicitationHandler());
        McpProtocolClientProtocolManager manager(createServer(fakeServer));
        manager.setUrlElicitationSupported(true);
        connect(&manager,
                &McpProtocolClientProtocolManager::elicitationRequested,
                this,
                [&manager](const TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::RequestId &id,
                           const TextAutoGenerateTextMcpProtocolCore::McpProtocolElicitRequest &request) {
                    const auto params = request.params();
                    const auto urlParams = std::get_if<TextAutoGenerateTextMcpProtocolCore::McpProtocolElicitRequestURLParams>(&params);
                    QVERIFY(urlParams);
                    QCOMPARE(urlParams->url(), u"https://example.com/authorize"_s);
                    QCOMPARE(urlParams->elicitationId(), u"elicit-1"_s);
                    TextAutoGenerateTextMcpProtocolCore::McpProtocolElicitResult result;
                    result.setAction(TextAutoGenerateTextMcpProtocolCore::McpProtocolElicitResult::Action::Accept);
                    manager.respondToElicitation(id, result);
                });
        const QSignalSpy completedSpy(&manager, &McpProtocolClientProtocolManager::elicitationCompleted);
        initialize(manager);
        manager.executeAction(McpProtocolClientProtocolManager::MethodType::ListTools);
        QTRY_VERIFY(!serverRequestResponse(fakeServer).isEmpty());
        QCOMPARE(serverRequestResponse(fakeServer).value("result"_L1).toObject().value("action"_L1).toString(), u"accept"_s);
        QTRY_COMPARE(completedSpy.count(), 1);
        QCOMPARE(completedSpy.at(0).at(0).toString(), u"elicit-1"_s);
    }
}

void McpProtocolClientProtocolManagerTest::shouldAnnounceRootsCapability()
{
    {
        // Not announced by default
        FakeMcpHttpServer fakeServer;
        fakeServer.setHandler(createHandler());
        McpProtocolClientProtocolManager manager(createServer(fakeServer));
        QVERIFY(!manager.rootsSupported());
        initialize(manager);
        const QJsonObject initialize = postedMessages(fakeServer, u"initialize"_s).constFirst();
        QVERIFY(!initialize.value("params"_L1).toObject().value("capabilities"_L1).toObject().contains("roots"_L1));
    }
    {
        FakeMcpHttpServer fakeServer;
        fakeServer.setHandler(createHandler());
        McpProtocolClientProtocolManager manager(createServer(fakeServer));
        manager.setRootsSupported(true);
        QVERIFY(manager.rootsSupported());
        initialize(manager);
        const QJsonObject initialize = postedMessages(fakeServer, u"initialize"_s).constFirst();
        const QJsonObject capabilities = initialize.value("params"_L1).toObject().value("capabilities"_L1).toObject();
        QCOMPARE(capabilities.value("roots"_L1).toObject(), QJsonObject({{"listChanged"_L1, true}}));
    }
}

void McpProtocolClientProtocolManagerTest::shouldAnswerRootsList()
{
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createHandler(u"2025-11-25"_s, [](const QJsonObject &obj, QTcpSocket *socket) {
        const QJsonObject roots{{"jsonrpc"_L1, u"2.0"_s}, {"id"_L1, u"srv-1"_s}, {"method"_L1, u"roots/list"_s}};
        FakeMcpHttpServer::sendEventStream(socket, FakeMcpHttpServer::jsonEvent(roots) + FakeMcpHttpServer::jsonEvent(result(obj.value("id"_L1))));
    }));
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    manager.setRootsSupported(true);
    TextAutoGenerateTextMcpProtocolCore::McpProtocolRoot root;
    root.setUri(u"file:///home/user/project"_s);
    root.setName(u"project"_s);
    manager.setRoots({root});
    initialize(manager);
    manager.executeAction(McpProtocolClientProtocolManager::MethodType::ListTools);
    QTRY_VERIFY(!serverRequestResponse(fakeServer).isEmpty());
    const QJsonArray roots = serverRequestResponse(fakeServer).value("result"_L1).toObject().value("roots"_L1).toArray();
    QCOMPARE(roots.count(), 1);
    QCOMPARE(roots.at(0).toObject().value("uri"_L1).toString(), u"file:///home/user/project"_s);
    QCOMPARE(roots.at(0).toObject().value("name"_L1).toString(), u"project"_s);
}

void McpProtocolClientProtocolManagerTest::shouldNotifyRootsListChanged()
{
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createHandler());
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    manager.setRootsSupported(true);
    TextAutoGenerateTextMcpProtocolCore::McpProtocolRoot root;
    root.setUri(u"file:///home/user/project"_s);
    // Not initialized: nothing is sent
    manager.setRoots({root});
    QCOMPARE(manager.roots().count(), 1);
    initialize(manager);
    QTRY_COMPARE(postedMessages(fakeServer, u"notifications/initialized"_s).count(), 1);
    QCOMPARE(postedMessages(fakeServer, u"notifications/roots/list_changed"_s).count(), 0);
    root.setUri(u"file:///home/user/other"_s);
    manager.setRoots({root});
    QTRY_COMPARE(postedMessages(fakeServer, u"notifications/roots/list_changed"_s).count(), 1);
    // Same list: nothing is sent
    manager.setRoots({root});
    manager.setRoots({});
    QTRY_COMPARE(postedMessages(fakeServer, u"notifications/roots/list_changed"_s).count(), 2);
}

void McpProtocolClientProtocolManagerTest::shouldAnnounceSamplingCapability()
{
    {
        // Not announced by default
        FakeMcpHttpServer fakeServer;
        fakeServer.setHandler(createHandler());
        McpProtocolClientProtocolManager manager(createServer(fakeServer));
        QVERIFY(!manager.samplingSupported());
        initialize(manager);
        const QJsonObject initialize = postedMessages(fakeServer, u"initialize"_s).constFirst();
        QVERIFY(!initialize.value("params"_L1).toObject().value("capabilities"_L1).toObject().contains("sampling"_L1));
    }
    {
        FakeMcpHttpServer fakeServer;
        fakeServer.setHandler(createHandler());
        McpProtocolClientProtocolManager manager(createServer(fakeServer));
        manager.setSamplingSupported(true);
        QVERIFY(manager.samplingSupported());
        initialize(manager);
        const QJsonObject initialize = postedMessages(fakeServer, u"initialize"_s).constFirst();
        const QJsonObject capabilities = initialize.value("params"_L1).toObject().value("capabilities"_L1).toObject();
        QCOMPARE(capabilities.value("sampling"_L1).toObject(), QJsonObject());
        QVERIFY(capabilities.contains("sampling"_L1));
    }
}

void McpProtocolClientProtocolManagerTest::shouldAnswerSamplingRequest()
{
    {
        // Not supported: method not found
        FakeMcpHttpServer fakeServer;
        fakeServer.setHandler(createSamplingHandler());
        McpProtocolClientProtocolManager manager(createServer(fakeServer));
        initialize(manager);
        manager.executeAction(McpProtocolClientProtocolManager::MethodType::ListTools);
        QTRY_VERIFY(!serverRequestResponse(fakeServer).isEmpty());
        QCOMPARE(serverRequestResponse(fakeServer).value("error"_L1).toObject().value("code"_L1).toInt(), -32601);
    }
    {
        // Rejected automatically without receiver
        FakeMcpHttpServer fakeServer;
        fakeServer.setHandler(createSamplingHandler());
        McpProtocolClientProtocolManager manager(createServer(fakeServer));
        manager.setSamplingSupported(true);
        initialize(manager);
        manager.executeAction(McpProtocolClientProtocolManager::MethodType::ListTools);
        QTRY_VERIFY(!serverRequestResponse(fakeServer).isEmpty());
        QCOMPARE(serverRequestResponse(fakeServer).value("error"_L1).toObject().value("code"_L1).toInt(), -1);
    }
    {
        // Rejected by receiver
        FakeMcpHttpServer fakeServer;
        fakeServer.setHandler(createSamplingHandler());
        McpProtocolClientProtocolManager manager(createServer(fakeServer));
        manager.setSamplingSupported(true);
        connect(&manager,
                &McpProtocolClientProtocolManager::samplingRequested,
                this,
                [&manager](const TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::RequestId &id,
                           [[maybe_unused]] const TextAutoGenerateTextMcpProtocolCore::McpProtocolCreateMessageRequest &request) {
                    manager.rejectSampling(id, u"No"_s);
                });
        initialize(manager);
        manager.executeAction(McpProtocolClientProtocolManager::MethodType::ListTools);
        QTRY_VERIFY(!serverRequestResponse(fakeServer).isEmpty());
        const QJsonObject error = serverRequestResponse(fakeServer).value("error"_L1).toObject();
        QCOMPARE(error.value("code"_L1).toInt(), -1);
        QCOMPARE(error.value("message"_L1).toString(), u"No"_s);
    }
    {
        // Answered by receiver
        FakeMcpHttpServer fakeServer;
        fakeServer.setHandler(createSamplingHandler());
        McpProtocolClientProtocolManager manager(createServer(fakeServer));
        manager.setSamplingSupported(true);
        int requested = 0;
        connect(&manager,
                &McpProtocolClientProtocolManager::samplingRequested,
                this,
                [&manager, &requested](const TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::RequestId &id,
                                       const TextAutoGenerateTextMcpProtocolCore::McpProtocolCreateMessageRequest &request) {
                    ++requested;
                    QCOMPARE(std::get<QString>(id), u"srv-1"_s);
                    QCOMPARE(request.params().maxTokens(), 100);
                    QCOMPARE(request.params().messages().count(), 1);
                    TextAutoGenerateTextMcpProtocolCore::McpProtocolTextContent content;
                    content.setText(u"Hi"_s);
                    TextAutoGenerateTextMcpProtocolCore::McpProtocolCreateMessageResult result;
                    result.setContent(content);
                    result.setModel(u"model"_s);
                    result.setRole(TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::Role::Assistant);
                    manager.respondToSampling(id, result);
                });
        initialize(manager);
        manager.executeAction(McpProtocolClientProtocolManager::MethodType::ListTools);
        QTRY_VERIFY(!serverRequestResponse(fakeServer).isEmpty());
        QCOMPARE(requested, 1);
        const QJsonObject result = serverRequestResponse(fakeServer).value("result"_L1).toObject();
        QCOMPARE(result.value("model"_L1).toString(), u"model"_s);
        QCOMPARE(result.value("role"_L1).toString(), u"assistant"_s);
        QCOMPARE(result.value("content"_L1).toObject().value("text"_L1).toString(), u"Hi"_s);
    }
}

void McpProtocolClientProtocolManagerTest::shouldAcceptOlderProtocolVersion_data()
{
    QTest::addColumn<QString>("protocolVersion");
    QTest::newRow("2024-11-05") << u"2024-11-05"_s;
    QTest::newRow("2025-03-26") << u"2025-03-26"_s;
    QTest::newRow("2025-06-18") << u"2025-06-18"_s;
}

void McpProtocolClientProtocolManagerTest::shouldAcceptOlderProtocolVersion()
{
    QFETCH(QString, protocolVersion);
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createHandler(protocolVersion));
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    const QSignalSpy errorSpy(&manager, &McpProtocolClientProtocolManager::error);
    initialize(manager);
    QCOMPARE(errorSpy.count(), 0);
    QCOMPARE(manager.initializeResult().protocolVersion(), protocolVersion);

    // Version chosen by server is sent in next requests
    const QSignalSpy receivedSpy(&manager, &McpProtocolClientProtocolManager::received);
    QVERIFY(manager.executeAction(McpProtocolClientProtocolManager::MethodType::ListTools) > 0);
    QTRY_COMPARE(receivedSpy.count(), 1);
    for (const auto &request : fakeServer.requests("POST")) {
        if (request.json().value("method"_L1).toString() == u"tools/list"_s) {
            QCOMPARE(request.header("MCP-Protocol-Version"), protocolVersion.toLatin1());
        }
    }
}

void McpProtocolClientProtocolManagerTest::shouldRejectUnsupportedProtocolVersion()
{
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createHandler(u"1999-01-01"_s));
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    const QSignalSpy errorSpy(&manager, &McpProtocolClientProtocolManager::error);
    const QSignalSpy initializedSpy(&manager, &McpProtocolClientProtocolManager::initialized);
    manager.initializeClient();
    QTRY_COMPARE(errorSpy.count(), 1);
    QCOMPARE(initializedSpy.count(), 0);
    QVERIFY(!manager.isInitialized());
}

void McpProtocolClientProtocolManagerTest::shouldCancelRequestWhenTimeoutExpired()
{
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createHandler(u"2025-11-25"_s, [](const QJsonObject &, QTcpSocket *) {
        // Never answer
    }));
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    manager.setRequestTimeout(std::chrono::milliseconds(200));
    initialize(manager);
    const QSignalSpy receivedSpy(&manager, &McpProtocolClientProtocolManager::received);
    const qint64 identifier = manager.executeAction(McpProtocolClientProtocolManager::MethodType::ListTools);
    QTRY_COMPARE(receivedSpy.count(), 1);
    QCOMPARE(receivedSpy.at(0).at(1).value<McpProtocolClientProtocolManager::MethodType>(), McpProtocolClientProtocolManager::MethodType::ListTools);
    const QJsonObject response = receivedSpy.at(0).at(0).toJsonObject();
    QCOMPARE(response.value("id"_L1).toInteger(), identifier);
    QCOMPARE(response.value("error"_L1).toObject().value("code"_L1).toInt(), -32001);
    // Server is informed
    QTRY_COMPARE(postedMessages(fakeServer, u"notifications/cancelled"_s).count(), 1);
    const QJsonObject params = postedMessages(fakeServer, u"notifications/cancelled"_s).constFirst().value("params"_L1).toObject();
    QCOMPARE(params.value("requestId"_L1).toInteger(), identifier);
}

void McpProtocolClientProtocolManagerTest::shouldNotTimeoutWhileElicitationIsPending()
{
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createHandler(u"2025-11-25"_s, [](const QJsonObject &, QTcpSocket *socket) {
        // Ask for user input, never answer request
        const QJsonObject elicit{{"jsonrpc"_L1, u"2.0"_s},
                                 {"id"_L1, u"srv-1"_s},
                                 {"method"_L1, u"elicitation/create"_s},
                                 {"params"_L1,
                                  QJsonObject{{"mode"_L1, u"form"_s},
                                              {"message"_L1, u"Name?"_s},
                                              {"requestedSchema"_L1, QJsonObject{{"type"_L1, u"object"_s}, {"properties"_L1, QJsonObject{}}}}}}};
        FakeMcpHttpServer::sendEventStream(socket, FakeMcpHttpServer::jsonEvent(elicit), false);
    }));
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    manager.setElicitationSupported(true);
    manager.setRequestTimeout(std::chrono::milliseconds(200));
    std::optional<TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::RequestId> elicitationId;
    connect(&manager,
            &McpProtocolClientProtocolManager::elicitationRequested,
            this,
            [&elicitationId](const TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::RequestId &id,
                             [[maybe_unused]] const TextAutoGenerateTextMcpProtocolCore::McpProtocolElicitRequest &request) {
                elicitationId = id;
            });
    initialize(manager);
    QList<QJsonObject> responses;
    connect(&manager,
            &McpProtocolClientProtocolManager::received,
            this,
            [&responses](const QJsonObject &obj, McpProtocolClientProtocolManager::MethodType type) {
                if (type == McpProtocolClientProtocolManager::MethodType::ListTools) {
                    responses.append(obj);
                }
            });
    manager.executeAction(McpProtocolClientProtocolManager::MethodType::ListTools);
    QTRY_VERIFY(elicitationId.has_value());
    // User takes time to answer: request doesn't time out
    QTest::qWait(600);
    QVERIFY(responses.isEmpty());
    QVERIFY(postedMessages(fakeServer, u"notifications/cancelled"_s).isEmpty());

    TextAutoGenerateTextMcpProtocolCore::McpProtocolElicitResult result;
    result.setAction(TextAutoGenerateTextMcpProtocolCore::McpProtocolElicitResult::Action::Cancel);
    manager.respondToElicitation(*elicitationId, result);
    QTRY_VERIFY(!serverRequestResponse(fakeServer).isEmpty());
    // Timeout restarts when user answered
    QTRY_COMPARE(responses.count(), 1);
    QCOMPARE(responses.constFirst().value("error"_L1).toObject().value("code"_L1).toInt(), -32001);
}

void McpProtocolClientProtocolManagerTest::shouldCancelRequest()
{
    FakeMcpHttpServer fakeServer;
    QList<QTcpSocket *> pendingSockets;
    fakeServer.setHandler(createHandler(u"2025-11-25"_s, [&pendingSockets](const QJsonObject &, QTcpSocket *socket) {
        pendingSockets.append(socket);
    }));
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    initialize(manager);
    const QSignalSpy receivedSpy(&manager, &McpProtocolClientProtocolManager::received);
    const qint64 identifier = manager.executeAction(McpProtocolClientProtocolManager::MethodType::ListTools);
    QTRY_COMPARE(pendingSockets.count(), 1);
    manager.cancelRequest(identifier, u"User cancelled"_s);
    QTRY_COMPARE(postedMessages(fakeServer, u"notifications/cancelled"_s).count(), 1);
    const QJsonObject params = postedMessages(fakeServer, u"notifications/cancelled"_s).constFirst().value("params"_L1).toObject();
    QCOMPARE(params.value("requestId"_L1).toInteger(), identifier);
    QCOMPARE(params.value("reason"_L1).toString(), u"User cancelled"_s);
    // Response received after cancellation is ignored
    sendJson(pendingSockets.constFirst(), result(identifier));
    QTest::qWait(100);
    QCOMPARE(receivedSpy.count(), 1);
    QCOMPARE(receivedSpy.at(0).at(1).value<McpProtocolClientProtocolManager::MethodType>(), McpProtocolClientProtocolManager::MethodType::Unknown);
}

void McpProtocolClientProtocolManagerTest::shouldRestartAfterStop()
{
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createHandler());
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    initialize(manager);
    const QSignalSpy finishedSpy(&manager, &McpProtocolClientProtocolManager::finished);
    manager.stopClient();
    QTRY_COMPARE(finishedSpy.count(), 1);
    QVERIFY(!manager.isInitialized());
    // Requests are refused when client is stopped
    QCOMPARE(manager.executeAction(McpProtocolClientProtocolManager::MethodType::Ping), -1);
    initialize(manager);
    QCOMPARE(postedMessages(fakeServer, u"initialize"_s).count(), 2);
}

void McpProtocolClientProtocolManagerTest::shouldCallTool()
{
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createHandler(u"2025-11-25"_s, [](const QJsonObject &obj, QTcpSocket *socket) {
        const QJsonObject params = obj.value("params"_L1).toObject();
        const QString text = u"%1:%2"_s.arg(params.value("name"_L1).toString(), params.value("arguments"_L1).toObject().value("city"_L1).toString());
        const QJsonObject content{{"type"_L1, u"text"_s}, {"text"_L1, text}};
        sendJson(socket, result(obj.value("id"_L1), QJsonObject{{"content"_L1, QJsonArray{content}}, {"isError"_L1, false}}));
    }));
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    // Not initialized
    QCOMPARE(manager.callTool(u"weather"_s), -1);
    initialize(manager);
    QCOMPARE(manager.callTool(QString()), -1);

    const QSignalSpy receivedSpy(&manager, &McpProtocolClientProtocolManager::received);
    const qint64 identifier = manager.callTool(u"weather"_s, QJsonObject{{"city"_L1, u"Paris"_s}});
    QVERIFY(identifier > 0);
    QTRY_COMPARE(receivedSpy.count(), 1);
    QCOMPARE(receivedSpy.at(0).at(1).value<McpProtocolClientProtocolManager::MethodType>(), McpProtocolClientProtocolManager::MethodType::CallTool);
    const QJsonObject response = receivedSpy.at(0).at(0).toJsonObject();
    QCOMPARE(response.value("id"_L1).toInteger(), identifier);
    const auto callToolResult = TextAutoGenerateTextMcpProtocolCore::McpProtocolCallToolResult::fromJson(response.value("result"_L1).toObject());
    QCOMPARE(callToolResult.content().count(), 1);
    const auto text = std::get_if<TextAutoGenerateTextMcpProtocolCore::McpProtocolTextContent>(&callToolResult.content().at(0));
    QVERIFY(text);
    QCOMPARE(text->text(), u"weather:Paris"_s);

    const QJsonObject request = postedMessages(fakeServer, u"tools/call"_s).constFirst();
    QCOMPARE(request.value("params"_L1).toObject().value("name"_L1).toString(), u"weather"_s);
}

void McpProtocolClientProtocolManagerTest::shouldNotCallToolWhenServerDoesNotSupportTools()
{
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createHandler(
        u"2025-11-25"_s,
        [](const QJsonObject &obj, QTcpSocket *socket) {
            sendJson(socket, result(obj.value("id"_L1)));
        },
        QJsonObject{}));
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    initialize(manager);
    QCOMPARE(manager.callTool(u"weather"_s), -1);
    QCOMPARE(manager.executeAction(McpProtocolClientProtocolManager::MethodType::ListTools), -1);
    QCOMPARE(manager.executeAction(McpProtocolClientProtocolManager::MethodType::ListPrompts), -1);
    QCOMPARE(manager.executeAction(McpProtocolClientProtocolManager::MethodType::ResourceTemplates), -1);
    QCOMPARE(manager.executeAction(McpProtocolClientProtocolManager::MethodType::ListResources), -1);
    // Ping is always allowed
    QVERIFY(manager.executeAction(McpProtocolClientProtocolManager::MethodType::Ping) > 0);
    QTest::qWait(100);
    QVERIFY(postedMessages(fakeServer, u"tools/call"_s).isEmpty());
}

void McpProtocolClientProtocolManagerTest::shouldGetPrompt()
{
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createHandler(
        u"2025-11-25"_s,
        [](const QJsonObject &obj, QTcpSocket *socket) {
            const QJsonObject params = obj.value("params"_L1).toObject();
            const QString text = u"%1:%2"_s.arg(params.value("name"_L1).toString(), params.value("arguments"_L1).toObject().value("code"_L1).toString());
            const QJsonObject message{{"role"_L1, u"user"_s}, {"content"_L1, QJsonObject{{"type"_L1, u"text"_s}, {"text"_L1, text}}}};
            sendJson(socket, result(obj.value("id"_L1), QJsonObject{{"description"_L1, u"Review code"_s}, {"messages"_L1, QJsonArray{message}}}));
        },
        QJsonObject{{"prompts"_L1, QJsonObject{}}}));
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    // Not initialized
    QCOMPARE(manager.getPrompt(u"review"_s), -1);
    initialize(manager);
    QCOMPARE(manager.getPrompt(QString()), -1);
    // Prompts are not tools
    QCOMPARE(manager.executeAction(McpProtocolClientProtocolManager::MethodType::GetPrompt), -1);

    const QSignalSpy receivedSpy(&manager, &McpProtocolClientProtocolManager::received);
    const qint64 identifier = manager.getPrompt(u"review"_s, {{u"code"_s, u"foo()"_s}});
    QVERIFY(identifier > 0);
    QTRY_COMPARE(receivedSpy.count(), 1);
    QCOMPARE(receivedSpy.at(0).at(1).value<McpProtocolClientProtocolManager::MethodType>(), McpProtocolClientProtocolManager::MethodType::GetPrompt);
    const QJsonObject response = receivedSpy.at(0).at(0).toJsonObject();
    QCOMPARE(response.value("id"_L1).toInteger(), identifier);
    // Not a paginated response: result is unchanged
    const QJsonObject resultObj = response.value("result"_L1).toObject();
    QCOMPARE(resultObj.keys(), (QStringList{u"description"_s, u"messages"_s}));
    const auto getPromptResult = TextAutoGenerateTextMcpProtocolCore::McpProtocolGetPromptResult::fromJson(resultObj);
    QCOMPARE(getPromptResult.messages().count(), 1);

    const QJsonObject request = postedMessages(fakeServer, u"prompts/get"_s).constFirst();
    const QJsonObject params = request.value("params"_L1).toObject();
    QCOMPARE(params.value("name"_L1).toString(), u"review"_s);
    QCOMPARE(params.value("arguments"_L1).toObject(), (QJsonObject{{"code"_L1, u"foo()"_s}}));
}

void McpProtocolClientProtocolManagerTest::shouldNotGetPromptWhenServerDoesNotSupportPrompts()
{
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createHandler());
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    initialize(manager);
    QCOMPARE(manager.getPrompt(u"review"_s), -1);
    QTest::qWait(100);
    QVERIFY(postedMessages(fakeServer, u"prompts/get"_s).isEmpty());
}

void McpProtocolClientProtocolManagerTest::shouldReadResource()
{
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createHandler(
        u"2025-11-25"_s,
        [](const QJsonObject &obj, QTcpSocket *socket) {
            const QString uri = obj.value("params"_L1).toObject().value("uri"_L1).toString();
            const QJsonObject contents{{"uri"_L1, uri}, {"mimeType"_L1, u"text/plain"_s}, {"text"_L1, u"hello"_s}};
            sendJson(socket, result(obj.value("id"_L1), QJsonObject{{"contents"_L1, QJsonArray{contents}}}));
        },
        QJsonObject{{"resources"_L1, QJsonObject{}}}));
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    // Not initialized
    QCOMPARE(manager.readResource(u"file:///foo.txt"_s), -1);
    initialize(manager);
    QCOMPARE(manager.readResource(QString()), -1);
    // Use readResource()
    QCOMPARE(manager.executeAction(McpProtocolClientProtocolManager::MethodType::ReadResource), -1);

    const QSignalSpy receivedSpy(&manager, &McpProtocolClientProtocolManager::received);
    const qint64 identifier = manager.readResource(u"file:///foo.txt"_s);
    QVERIFY(identifier > 0);
    QTRY_COMPARE(receivedSpy.count(), 1);
    QCOMPARE(receivedSpy.at(0).at(1).value<McpProtocolClientProtocolManager::MethodType>(), McpProtocolClientProtocolManager::MethodType::ReadResource);
    const QJsonObject response = receivedSpy.at(0).at(0).toJsonObject();
    QCOMPARE(response.value("id"_L1).toInteger(), identifier);
    // Not a paginated response: result is unchanged
    const QJsonObject resultObj = response.value("result"_L1).toObject();
    QCOMPARE(resultObj.keys(), (QStringList{u"contents"_s}));
    const auto readResourceResult = TextAutoGenerateTextMcpProtocolCore::McpProtocolReadResourceResult::fromJson(resultObj);
    QCOMPARE(readResourceResult.contents().count(), 1);

    const QJsonObject request = postedMessages(fakeServer, u"resources/read"_s).constFirst();
    QCOMPARE(request.value("params"_L1).toObject().value("uri"_L1).toString(), u"file:///foo.txt"_s);
}

void McpProtocolClientProtocolManagerTest::shouldNotReadResourceWhenServerDoesNotSupportResources()
{
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createHandler());
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    initialize(manager);
    QCOMPARE(manager.readResource(u"file:///foo.txt"_s), -1);
    QTest::qWait(100);
    QVERIFY(postedMessages(fakeServer, u"resources/read"_s).isEmpty());
}

namespace
{
QJsonObject tool(const QString &name)
{
    return QJsonObject{{"name"_L1, name}, {"inputSchema"_L1, QJsonObject{{"type"_L1, u"object"_s}}}};
}

QStringList toolNames(const QJsonObject &response)
{
    QStringList names;
    const QJsonArray tools = response.value("result"_L1).toObject().value("tools"_L1).toArray();
    for (const auto &t : tools) {
        names.append(t.toObject().value("name"_L1).toString());
    }
    return names;
}
}

void McpProtocolClientProtocolManagerTest::shouldFetchAllPages()
{
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createHandler(u"2025-11-25"_s, [](const QJsonObject &obj, QTcpSocket *socket) {
        const QString cursor = obj.value("params"_L1).toObject().value("cursor"_L1).toString();
        QJsonObject page;
        if (cursor.isEmpty()) {
            page = QJsonObject{{"tools"_L1, QJsonArray{tool(u"a"_s), tool(u"b"_s)}}, {"nextCursor"_L1, u"c1"_s}};
        } else if (cursor == u"c1"_s) {
            page = QJsonObject{{"tools"_L1, QJsonArray{tool(u"c"_s)}}, {"nextCursor"_L1, u"c2"_s}};
        } else {
            page = QJsonObject{{"tools"_L1, QJsonArray{tool(u"d"_s)}}};
        }
        sendJson(socket, result(obj.value("id"_L1), page));
    }));
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    initialize(manager);
    const QSignalSpy receivedSpy(&manager, &McpProtocolClientProtocolManager::received);
    const qint64 identifier = manager.executeAction(McpProtocolClientProtocolManager::MethodType::ListTools);
    QTRY_COMPARE(receivedSpy.count(), 1);
    QTest::qWait(100);
    // Only one response with all pages
    QCOMPARE(receivedSpy.count(), 1);
    QCOMPARE(receivedSpy.at(0).at(1).value<McpProtocolClientProtocolManager::MethodType>(), McpProtocolClientProtocolManager::MethodType::ListTools);
    const QJsonObject response = receivedSpy.at(0).at(0).toJsonObject();
    QCOMPARE(response.value("id"_L1).toInteger(), identifier);
    QCOMPARE(toolNames(response), QStringList({u"a"_s, u"b"_s, u"c"_s, u"d"_s}));
    QVERIFY(!response.value("result"_L1).toObject().contains("nextCursor"_L1));

    const auto requests = postedMessages(fakeServer, u"tools/list"_s);
    QCOMPARE(requests.count(), 3);
    QVERIFY(!requests.at(0).contains("params"_L1));
    QCOMPARE(requests.at(1).value("params"_L1).toObject().value("cursor"_L1).toString(), u"c1"_s);
    QCOMPARE(requests.at(2).value("params"_L1).toObject().value("cursor"_L1).toString(), u"c2"_s);
}

void McpProtocolClientProtocolManagerTest::shouldStopPaginationWhenCursorDoesNotChange()
{
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createHandler(u"2025-11-25"_s, [](const QJsonObject &obj, QTcpSocket *socket) {
        sendJson(socket, result(obj.value("id"_L1), QJsonObject{{"tools"_L1, QJsonArray{tool(u"a"_s)}}, {"nextCursor"_L1, u"same"_s}}));
    }));
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    initialize(manager);
    const QSignalSpy receivedSpy(&manager, &McpProtocolClientProtocolManager::received);
    manager.executeAction(McpProtocolClientProtocolManager::MethodType::ListTools);
    QTRY_COMPARE(receivedSpy.count(), 1);
    QCOMPARE(postedMessages(fakeServer, u"tools/list"_s).count(), 2);
    QCOMPARE(toolNames(receivedSpy.at(0).at(0).toJsonObject()), QStringList({u"a"_s, u"a"_s}));
}

void McpProtocolClientProtocolManagerTest::shouldFetchPageWithEmptyCursor()
{
    // Empty string is a valid opaque cursor: only absence of nextCursor ends pagination
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createHandler(u"2025-11-25"_s, [](const QJsonObject &obj, QTcpSocket *socket) {
        const QJsonObject params = obj.value("params"_L1).toObject();
        QJsonObject page;
        if (!params.contains("cursor"_L1)) {
            page = QJsonObject{{"tools"_L1, QJsonArray{tool(u"a"_s)}}, {"nextCursor"_L1, QString()}};
        } else {
            page = QJsonObject{{"tools"_L1, QJsonArray{tool(u"b"_s)}}};
        }
        sendJson(socket, result(obj.value("id"_L1), page));
    }));
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    initialize(manager);
    const QSignalSpy receivedSpy(&manager, &McpProtocolClientProtocolManager::received);
    manager.executeAction(McpProtocolClientProtocolManager::MethodType::ListTools);
    QTRY_COMPARE(receivedSpy.count(), 1);
    QCOMPARE(toolNames(receivedSpy.at(0).at(0).toJsonObject()), QStringList({u"a"_s, u"b"_s}));
    const auto requests = postedMessages(fakeServer, u"tools/list"_s);
    QCOMPARE(requests.count(), 2);
    QVERIFY(requests.at(1).value("params"_L1).toObject().contains("cursor"_L1));
    QCOMPARE(requests.at(1).value("params"_L1).toObject().value("cursor"_L1).toString(), QString());
}

void McpProtocolClientProtocolManagerTest::shouldReturnErrorOfPage()
{
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createHandler(u"2025-11-25"_s, [](const QJsonObject &obj, QTcpSocket *socket) {
        if (obj.value("params"_L1).toObject().value("cursor"_L1).toString().isEmpty()) {
            sendJson(socket, result(obj.value("id"_L1), QJsonObject{{"tools"_L1, QJsonArray{tool(u"a"_s)}}, {"nextCursor"_L1, u"c1"_s}}));
        } else {
            const QJsonObject error{{"code"_L1, -32602}, {"message"_L1, u"Invalid cursor"_s}};
            sendJson(socket, QJsonObject{{"jsonrpc"_L1, u"2.0"_s}, {"id"_L1, obj.value("id"_L1)}, {"error"_L1, error}});
        }
    }));
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    initialize(manager);
    const QSignalSpy receivedSpy(&manager, &McpProtocolClientProtocolManager::received);
    const qint64 identifier = manager.executeAction(McpProtocolClientProtocolManager::MethodType::ListTools);
    QTRY_COMPARE(receivedSpy.count(), 1);
    const QJsonObject response = receivedSpy.at(0).at(0).toJsonObject();
    QCOMPARE(response.value("id"_L1).toInteger(), identifier);
    QCOMPARE(response.value("error"_L1).toObject().value("code"_L1).toInt(), -32602);
}

void McpProtocolClientProtocolManagerTest::shouldEmitListChangedSignals()
{
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createHandler(u"2025-11-25"_s, [](const QJsonObject &obj, QTcpSocket *socket) {
        // Server sends notifications in stream before response
        QByteArray events;
        for (const auto &method : {u"notifications/tools/list_changed"_s, u"notifications/prompts/list_changed"_s, u"notifications/resources/list_changed"_s}) {
            events += FakeMcpHttpServer::jsonEvent(QJsonObject{{"jsonrpc"_L1, u"2.0"_s}, {"method"_L1, method}});
        }
        FakeMcpHttpServer::sendEventStream(socket, events + FakeMcpHttpServer::jsonEvent(result(obj.value("id"_L1))));
    }));
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    initialize(manager);
    const QSignalSpy toolsSpy(&manager, &McpProtocolClientProtocolManager::toolsListChanged);
    const QSignalSpy promptsSpy(&manager, &McpProtocolClientProtocolManager::promptsListChanged);
    const QSignalSpy resourcesSpy(&manager, &McpProtocolClientProtocolManager::resourcesListChanged);
    const QSignalSpy receivedSpy(&manager, &McpProtocolClientProtocolManager::received);
    manager.executeAction(McpProtocolClientProtocolManager::MethodType::Ping);
    QTRY_COMPARE(receivedSpy.count(), 4);
    QCOMPARE(toolsSpy.count(), 1);
    QCOMPARE(promptsSpy.count(), 1);
    QCOMPARE(resourcesSpy.count(), 1);
    // Notifications are still emitted with received()
    QCOMPARE(receivedSpy.at(0).at(1).value<McpProtocolClientProtocolManager::MethodType>(), McpProtocolClientProtocolManager::MethodType::ServerNotification);
}

void McpProtocolClientProtocolManagerTest::shouldLogMessages()
{
    using MessageInfo = McpProtocolClientProtocolManager::MessageInfo;
    using MessageDirection = McpProtocolClientProtocolManager::MessageDirection;
    using MethodType = McpProtocolClientProtocolManager::MethodType;
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createHandler());
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    QList<MessageInfo> infos;
    connect(&manager, &McpProtocolClientProtocolManager::messageLogged, this, [&infos](const MessageInfo &info) {
        infos.append(info);
    });
    initialize(manager);
    // server/discover probe (refused by server), then initialize
    QCOMPARE(infos.count(), 4);
    QCOMPARE(infos.at(0).direction, MessageDirection::Sent);
    QCOMPARE(infos.at(0).type, MethodType::Discover);
    QCOMPARE(infos.at(0).message.value("method"_L1).toString(), u"server/discover"_s);
    QCOMPARE(infos.at(1).direction, MessageDirection::Received);
    QCOMPARE(infos.at(1).type, MethodType::Discover);
    QCOMPARE(infos.at(2).direction, MessageDirection::Sent);
    QCOMPARE(infos.at(2).type, MethodType::Initialize);
    QCOMPARE(infos.at(2).message.value("method"_L1).toString(), u"initialize"_s);
    QVERIFY(infos.at(2).dateTime.isValid());
    QCOMPARE(infos.at(2).elapsedMs, -1);
    QCOMPARE(infos.at(3).direction, MessageDirection::Received);
    QCOMPARE(infos.at(3).type, MethodType::Initialize);
    QCOMPARE(infos.at(3).identifier, infos.at(2).identifier);
    QVERIFY(infos.at(3).elapsedMs >= 0);

    infos.clear();
    const qint64 identifier = manager.executeAction(MethodType::ListTools);
    QTRY_COMPARE(infos.count(), 2);
    QCOMPARE(infos.at(0).direction, MessageDirection::Sent);
    QCOMPARE(infos.at(0).identifier, identifier);
    QCOMPARE(infos.at(0).type, MethodType::ListTools);
    QCOMPARE(infos.at(1).direction, MessageDirection::Received);
    QCOMPARE(infos.at(1).identifier, identifier);
    QCOMPARE(infos.at(1).type, MethodType::ListTools);
    QVERIFY(infos.at(1).message.contains("result"_L1));
}

void McpProtocolClientProtocolManagerTest::shouldSubscribeResource()
{
    using MethodType = McpProtocolClientProtocolManager::MethodType;
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createHandler(
        u"2025-11-25"_s,
        [](const QJsonObject &obj, QTcpSocket *socket) {
            // Server informs that subscribed resource changed before response
            const QJsonObject updated{{"jsonrpc"_L1, u"2.0"_s},
                                      {"method"_L1, u"notifications/resources/updated"_s},
                                      {"params"_L1, QJsonObject{{"uri"_L1, obj.value("params"_L1).toObject().value("uri"_L1)}}}};
            FakeMcpHttpServer::sendEventStream(socket, FakeMcpHttpServer::jsonEvent(updated) + FakeMcpHttpServer::jsonEvent(result(obj.value("id"_L1))));
        },
        QJsonObject{{"resources"_L1, QJsonObject{{"subscribe"_L1, true}}}}));
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    // Not initialized
    QCOMPARE(manager.subscribeResource(u"file:///foo.txt"_s), -1);
    initialize(manager);
    QCOMPARE(manager.subscribeResource(QString()), -1);
    // Use subscribeResource()
    QCOMPARE(manager.executeAction(MethodType::SubscribeResource), -1);

    const QSignalSpy updatedSpy(&manager, &McpProtocolClientProtocolManager::resourceUpdated);
    const QSignalSpy receivedSpy(&manager, &McpProtocolClientProtocolManager::received);
    const qint64 identifier = manager.subscribeResource(u"file:///foo.txt"_s);
    QVERIFY(identifier > 0);
    QTRY_COMPARE(receivedSpy.count(), 2);
    QCOMPARE(updatedSpy.count(), 1);
    QCOMPARE(updatedSpy.at(0).at(0).toString(), u"file:///foo.txt"_s);
    QCOMPARE(receivedSpy.at(1).at(1).value<MethodType>(), MethodType::SubscribeResource);
    QCOMPARE(receivedSpy.at(1).at(0).toJsonObject().value("id"_L1).toInteger(), identifier);
    QCOMPARE(postedMessages(fakeServer, u"resources/subscribe"_s).constFirst().value("params"_L1).toObject().value("uri"_L1).toString(), u"file:///foo.txt"_s);

    const qint64 unsubscribeIdentifier = manager.unsubscribeResource(u"file:///foo.txt"_s);
    QVERIFY(unsubscribeIdentifier > 0);
    QTRY_COMPARE(receivedSpy.count(), 4);
    QCOMPARE(receivedSpy.at(3).at(1).value<MethodType>(), MethodType::UnsubscribeResource);
    QCOMPARE(postedMessages(fakeServer, u"resources/unsubscribe"_s).count(), 1);
}

void McpProtocolClientProtocolManagerTest::shouldNotSubscribeWhenServerDoesNotSupportSubscription()
{
    FakeMcpHttpServer fakeServer;
    // Resources without "subscribe"
    fakeServer.setHandler(createHandler(
        u"2025-11-25"_s,
        [](const QJsonObject &obj, QTcpSocket *socket) {
            sendJson(socket, result(obj.value("id"_L1)));
        },
        QJsonObject{{"resources"_L1, QJsonObject{}}}));
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    initialize(manager);
    QCOMPARE(manager.subscribeResource(u"file:///foo.txt"_s), -1);
    QCOMPARE(manager.unsubscribeResource(u"file:///foo.txt"_s), -1);
    QTest::qWait(100);
    QVERIFY(postedMessages(fakeServer, u"resources/subscribe"_s).isEmpty());
}

void McpProtocolClientProtocolManagerTest::shouldEmitLoggingMessage()
{
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createHandler(u"2025-11-25"_s, [](const QJsonObject &obj, QTcpSocket *socket) {
        const QJsonObject log{{"jsonrpc"_L1, u"2.0"_s},
                              {"method"_L1, u"notifications/message"_s},
                              {"params"_L1, QJsonObject{{"level"_L1, u"warning"_s}, {"logger"_L1, u"db"_s}, {"data"_L1, u"Slow query"_s}}}};
        FakeMcpHttpServer::sendEventStream(socket, FakeMcpHttpServer::jsonEvent(log) + FakeMcpHttpServer::jsonEvent(result(obj.value("id"_L1))));
    }));
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    initialize(manager);
    QList<TextAutoGenerateTextMcpProtocolCore::McpProtocolLoggingMessageNotificationParams> logs;
    connect(&manager,
            &McpProtocolClientProtocolManager::loggingMessageReceived,
            this,
            [&logs](const TextAutoGenerateTextMcpProtocolCore::McpProtocolLoggingMessageNotificationParams &params) {
                logs.append(params);
            });
    manager.executeAction(McpProtocolClientProtocolManager::MethodType::Ping);
    QTRY_COMPARE(logs.count(), 1);
    QCOMPARE(logs.at(0).level(), TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::LoggingLevel::Warning);
    QCOMPARE(logs.at(0).logger(), u"db"_s);
    QCOMPARE(logs.at(0).data().toString(), u"Slow query"_s);
}

void McpProtocolClientProtocolManagerTest::shouldEmitProgress()
{
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createHandler(u"2025-11-25"_s, [](const QJsonObject &obj, QTcpSocket *socket) {
        // Server reports progress with token sent by client, then an unknown token
        const QJsonValue token = obj.value("params"_L1).toObject().value("_meta"_L1).toObject().value("progressToken"_L1);
        const auto progress = [](const QJsonValue &progressToken, double value) {
            return QJsonObject{{"jsonrpc"_L1, u"2.0"_s},
                               {"method"_L1, u"notifications/progress"_s},
                               {"params"_L1, QJsonObject{{"progressToken"_L1, progressToken}, {"progress"_L1, value}, {"total"_L1, 2}}}};
        };
        FakeMcpHttpServer::sendEventStream(socket,
                                           FakeMcpHttpServer::jsonEvent(progress(token, 1)) + FakeMcpHttpServer::jsonEvent(progress(u"unknown"_s, 1))
                                               + FakeMcpHttpServer::jsonEvent(progress(token, 2))
                                               + FakeMcpHttpServer::jsonEvent(result(obj.value("id"_L1), QJsonObject{{"content"_L1, QJsonArray{}}})));
    }));
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    initialize(manager);
    const QSignalSpy progressSpy(&manager, &McpProtocolClientProtocolManager::progressReceived);
    const QSignalSpy receivedSpy(&manager, &McpProtocolClientProtocolManager::received);
    const qint64 identifier = manager.callTool(u"weather"_s);
    QVERIFY(identifier > 0);
    QTRY_COMPARE(receivedSpy.count(), 4);
    QCOMPARE(progressSpy.count(), 2);
    QCOMPARE(progressSpy.at(0).at(0).toLongLong(), identifier);
    QCOMPARE(progressSpy.at(1).at(0).toLongLong(), identifier);

    const QJsonObject request = postedMessages(fakeServer, u"tools/call"_s).constFirst();
    QCOMPARE(request.value("params"_L1).toObject().value("_meta"_L1).toObject().value("progressToken"_L1).toInteger(), identifier);
}

void McpProtocolClientProtocolManagerTest::shouldComplete()
{
    using MethodType = McpProtocolClientProtocolManager::MethodType;
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createHandler(
        u"2025-11-25"_s,
        [](const QJsonObject &obj, QTcpSocket *socket) {
            const QString value = obj.value("params"_L1).toObject().value("argument"_L1).toObject().value("value"_L1).toString();
            const QJsonObject completion{{"values"_L1, QJsonArray{QString(value + u"thon"_s), QString(value + u"tch"_s)}}, {"hasMore"_L1, false}};
            sendJson(socket, result(obj.value("id"_L1), QJsonObject{{"completion"_L1, completion}}));
        },
        QJsonObject{{"prompts"_L1, QJsonObject{}}, {"completions"_L1, QJsonObject{}}}));
    McpProtocolClientProtocolManager manager(createServer(fakeServer));

    TextAutoGenerateTextMcpProtocolCore::McpProtocolPromptReference ref;
    ref.setName(u"review"_s);
    TextAutoGenerateTextMcpProtocolCore::McpProtocolCompleteRequestParams::Argument argument;
    argument.setName(u"language"_s);
    argument.setValue(u"py"_s);
    TextAutoGenerateTextMcpProtocolCore::McpProtocolCompleteRequestParams params;
    params.setRef(ref);
    params.setArgument(argument);
    // Not initialized
    QCOMPARE(manager.complete(params), -1);
    initialize(manager);
    QCOMPARE(manager.complete({}), -1);
    QCOMPARE(manager.executeAction(MethodType::Complete), -1);

    const QSignalSpy receivedSpy(&manager, &McpProtocolClientProtocolManager::received);
    const qint64 identifier = manager.complete(params);
    QVERIFY(identifier > 0);
    QTRY_COMPARE(receivedSpy.count(), 1);
    QCOMPARE(receivedSpy.at(0).at(1).value<MethodType>(), MethodType::Complete);
    const QJsonObject response = receivedSpy.at(0).at(0).toJsonObject();
    QCOMPARE(response.value("id"_L1).toInteger(), identifier);
    const auto completeResult = TextAutoGenerateTextMcpProtocolCore::McpProtocolCompleteResult::fromJson(response.value("result"_L1).toObject());
    QCOMPARE(completeResult.completion().values(), (QStringList{u"python"_s, u"pytch"_s}));

    const QJsonObject requestParams = postedMessages(fakeServer, u"completion/complete"_s).constFirst().value("params"_L1).toObject();
    QCOMPARE(requestParams.value("ref"_L1).toObject(), (QJsonObject{{"type"_L1, u"ref/prompt"_s}, {"name"_L1, u"review"_s}}));
    QCOMPARE(requestParams.value("argument"_L1).toObject(), (QJsonObject{{"name"_L1, u"language"_s}, {"value"_L1, u"py"_s}}));
}

void McpProtocolClientProtocolManagerTest::shouldSetLoggingLevel()
{
    using MethodType = McpProtocolClientProtocolManager::MethodType;
    using LoggingLevel = TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::LoggingLevel;
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createHandler(
        u"2025-11-25"_s,
        [](const QJsonObject &obj, QTcpSocket *socket) {
            sendJson(socket, result(obj.value("id"_L1)));
        },
        QJsonObject{{"logging"_L1, QJsonObject{}}}));
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    // Not initialized
    QCOMPARE(manager.setLoggingLevel(LoggingLevel::Info), -1);
    initialize(manager);
    QCOMPARE(manager.setLoggingLevel(LoggingLevel::Unknown), -1);
    QCOMPARE(manager.executeAction(MethodType::SetLoggingLevel), -1);

    const QSignalSpy receivedSpy(&manager, &McpProtocolClientProtocolManager::received);
    const qint64 identifier = manager.setLoggingLevel(LoggingLevel::Warning);
    QVERIFY(identifier > 0);
    QTRY_COMPARE(receivedSpy.count(), 1);
    QCOMPARE(receivedSpy.at(0).at(1).value<MethodType>(), MethodType::SetLoggingLevel);
    QCOMPARE(receivedSpy.at(0).at(0).toJsonObject().value("id"_L1).toInteger(), identifier);
    QCOMPARE(postedMessages(fakeServer, u"logging/setLevel"_s).constFirst().value("params"_L1).toObject(), (QJsonObject{{"level"_L1, u"warning"_s}}));
}

void McpProtocolClientProtocolManagerTest::shouldNotCompleteOrSetLevelWhenServerDoesNotSupportIt()
{
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createHandler());
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    initialize(manager);
    TextAutoGenerateTextMcpProtocolCore::McpProtocolPromptReference ref;
    ref.setName(u"review"_s);
    TextAutoGenerateTextMcpProtocolCore::McpProtocolCompleteRequestParams::Argument argument;
    argument.setName(u"language"_s);
    TextAutoGenerateTextMcpProtocolCore::McpProtocolCompleteRequestParams params;
    params.setRef(ref);
    params.setArgument(argument);
    QCOMPARE(manager.complete(params), -1);
    QCOMPARE(manager.setLoggingLevel(TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::LoggingLevel::Info), -1);
    QTest::qWait(100);
    QVERIFY(postedMessages(fakeServer, u"completion/complete"_s).isEmpty());
    QVERIFY(postedMessages(fakeServer, u"logging/setLevel"_s).isEmpty());
}

void McpProtocolClientProtocolManagerTest::shouldProbeServerWithDiscover()
{
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createHandler());
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    manager.setElicitationSupported(true);
    const QSignalSpy errorSpy(&manager, &McpProtocolClientProtocolManager::error);
    initialize(manager);
    // Server refused server/discover (-32601): initialize is used
    QVERIFY(!manager.discoverResult().has_value());
    QCOMPARE(postedMessages(fakeServer, u"server/discover"_s).count(), 1);
    QCOMPARE(postedMessages(fakeServer, u"initialize"_s).count(), 1);
    QCOMPARE(errorSpy.count(), 0);
    // Stateless request: version, capabilities and client info are in _meta
    const QJsonObject meta = postedMessages(fakeServer, u"server/discover"_s).constFirst().value("params"_L1).toObject().value("_meta"_L1).toObject();
    QCOMPARE(meta.value("io.modelcontextprotocol/protocolVersion"_L1).toString(), u"2026-07-28"_s);
    QVERIFY(meta.value("io.modelcontextprotocol/clientCapabilities"_L1).toObject().contains("elicitation"_L1));
    QVERIFY(!meta.value("io.modelcontextprotocol/clientInfo"_L1).toObject().value("name"_L1).toString().isEmpty());
}

void McpProtocolClientProtocolManagerTest::shouldKeepDiscoverResult()
{
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createDiscoverHandler([](const QJsonObject &obj, QTcpSocket *socket) {
        sendJson(socket, result(obj.value("id"_L1), discoverResult({u"2026-07-28"_s, u"2025-11-25"_s})));
    }));
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    // Server requests use input_required results: stateless protocol is preferred
    manager.setElicitationSupported(true);
    initialize(manager);
    QVERIFY(manager.discoverResult().has_value());
    QCOMPARE(manager.discoverResult()->supportedVersions(), QStringList({u"2026-07-28"_s, u"2025-11-25"_s}));
    QVERIFY(manager.isStateless());
    QCOMPARE(postedMessages(fakeServer, u"initialize"_s).count(), 0);
}

void McpProtocolClientProtocolManagerTest::shouldUseStatelessProtocol()
{
    using MethodType = McpProtocolClientProtocolManager::MethodType;
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createDiscoverHandler([](const QJsonObject &obj, QTcpSocket *socket) {
        sendJson(socket, result(obj.value("id"_L1), discoverResult({u"2026-07-28"_s, u"2025-11-25"_s})));
    }));
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    initialize(manager);
    QVERIFY(manager.isStateless());
    QCOMPARE(postedMessages(fakeServer, u"initialize"_s).count(), 0);
    QCOMPARE(postedMessages(fakeServer, u"notifications/initialized"_s).count(), 0);
    QCOMPARE(manager.initializeResult(), TextAutoGenerateTextMcpProtocolCore::McpProtocolInitializeResult());

    // Capabilities come from server/discover
    QVERIFY(manager.serverSupports(MethodType::ListTools));
    QVERIFY(!manager.serverSupports(MethodType::ListPrompts));
    QCOMPARE(manager.getPrompt(u"foo"_s), -1);

    const QSignalSpy receivedSpy(&manager, &McpProtocolClientProtocolManager::received);
    const qint64 identifier = manager.executeAction(MethodType::ListTools);
    QVERIFY(identifier > 0);
    QTRY_COMPARE(receivedSpy.count(), 1);
    QCOMPARE(receivedSpy.at(0).at(1).value<MethodType>(), MethodType::ListTools);

    const QList<QJsonObject> messages = postedMessages(fakeServer, u"tools/list"_s);
    QCOMPARE(messages.count(), 1);
    const QJsonObject meta = messages.constFirst().value("params"_L1).toObject().value("_meta"_L1).toObject();
    QCOMPARE(meta.value("io.modelcontextprotocol/protocolVersion"_L1).toString(), u"2026-07-28"_s);
    QVERIFY(meta.value("io.modelcontextprotocol/clientCapabilities"_L1).isObject());
    QVERIFY(!meta.value("io.modelcontextprotocol/clientInfo"_L1).toObject().value("name"_L1).toString().isEmpty());
    QVERIFY(!meta.contains("io.modelcontextprotocol/logLevel"_L1));

    const qint64 callId = manager.callTool(u"tool"_s);
    QVERIFY(callId > 0);
    QTRY_COMPARE(postedMessages(fakeServer, u"tools/call"_s).count(), 1);
    // Progress token is kept with stateless "_meta"
    const QJsonObject callMeta = postedMessages(fakeServer, u"tools/call"_s).constFirst().value("params"_L1).toObject().value("_meta"_L1).toObject();
    QCOMPARE(callMeta.value("progressToken"_L1).toInteger(), callId);
    QCOMPARE(callMeta.value("io.modelcontextprotocol/protocolVersion"_L1).toString(), u"2026-07-28"_s);
}

void McpProtocolClientProtocolManagerTest::shouldSendLogLevelWithStatelessProtocol()
{
    using MethodType = McpProtocolClientProtocolManager::MethodType;
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createDiscoverHandler([](const QJsonObject &obj, QTcpSocket *socket) {
        sendJson(socket,
                 result(obj.value("id"_L1), discoverResult({u"2026-07-28"_s}, QJsonObject{{"tools"_L1, QJsonObject{}}, {"logging"_L1, QJsonObject{}}})));
    }));
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    initialize(manager);
    QVERIFY(manager.isStateless());

    const QSignalSpy receivedSpy(&manager, &McpProtocolClientProtocolManager::received);
    const qint64 identifier = manager.setLoggingLevel(TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::LoggingLevel::Warning);
    QVERIFY(identifier > 0);
    QTRY_COMPARE(receivedSpy.count(), 1);
    QCOMPARE(receivedSpy.at(0).at(1).value<MethodType>(), MethodType::SetLoggingLevel);
    // logging/setLevel doesn't exist anymore: level is sent in "_meta"
    QVERIFY(postedMessages(fakeServer, u"logging/setLevel"_s).isEmpty());
    const QList<QJsonObject> pings = postedMessages(fakeServer, u"ping"_s);
    QCOMPARE(pings.count(), 1);
    QCOMPARE(pings.constFirst().value("params"_L1).toObject().value("_meta"_L1).toObject().value("io.modelcontextprotocol/logLevel"_L1).toString(),
             u"warning"_s);

    QVERIFY(manager.executeAction(MethodType::ListTools) > 0);
    QTRY_COMPARE(receivedSpy.count(), 2);
    const QJsonObject meta = postedMessages(fakeServer, u"tools/list"_s).constFirst().value("params"_L1).toObject().value("_meta"_L1).toObject();
    QCOMPARE(meta.value("io.modelcontextprotocol/logLevel"_L1).toString(), u"warning"_s);
}

void McpProtocolClientProtocolManagerTest::shouldInitializeWhenDiscoverIsIgnored()
{
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createDiscoverHandler([](const QJsonObject &, QTcpSocket *) {
        // Never answer
    }));
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    manager.setRequestTimeout(std::chrono::milliseconds(300));
    const QSignalSpy errorSpy(&manager, &McpProtocolClientProtocolManager::error);
    initialize(manager);
    QVERIFY(!manager.discoverResult().has_value());
    QCOMPARE(errorSpy.count(), 0);
    // Request sent before initialize is not cancelled
    QCOMPARE(postedMessages(fakeServer, u"notifications/cancelled"_s).count(), 0);
}

void McpProtocolClientProtocolManagerTest::shouldIgnoreHttpErrorOfDiscover()
{
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createDiscoverHandler([](const QJsonObject &obj, QTcpSocket *socket) {
        // Server using protocol 2025-11-25 needs a session
        const QJsonObject error{{"jsonrpc"_L1, u"2.0"_s},
                                {"id"_L1, obj.value("id"_L1)},
                                {"error"_L1, QJsonObject{{"code"_L1, -32600}, {"message"_L1, u"Server not initialized"_s}}}};
        FakeMcpHttpServer::sendResponse(socket, 400, "application/json", QJsonDocument(error).toJson(QJsonDocument::Compact));
    }));
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    const QSignalSpy errorSpy(&manager, &McpProtocolClientProtocolManager::error);
    initialize(manager);
    QVERIFY(!manager.discoverResult().has_value());
    // HTTP error of the probe is not reported to user
    QCOMPARE(errorSpy.count(), 0);
}

void McpProtocolClientProtocolManagerTest::shouldAnnounceServerRequestsWithStatelessProtocol()
{
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createDiscoverHandler([](const QJsonObject &obj, QTcpSocket *socket) {
        sendJson(socket, result(obj.value("id"_L1), discoverResult({u"2026-07-28"_s})));
    }));
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    manager.setElicitationSupported(true);
    manager.setRootsSupported(true);
    initialize(manager);
    QVERIFY(manager.isStateless());
    QCOMPARE(postedMessages(fakeServer, u"initialize"_s).count(), 0);
    QVERIFY(manager.executeAction(McpProtocolClientProtocolManager::MethodType::ListTools) > 0);
    QTRY_COMPARE(postedMessages(fakeServer, u"tools/list"_s).count(), 1);
    const QJsonObject capabilities = postedMessages(fakeServer, u"tools/list"_s)
                                         .constFirst()
                                         .value("params"_L1)
                                         .toObject()
                                         .value("_meta"_L1)
                                         .toObject()
                                         .value("io.modelcontextprotocol/clientCapabilities"_L1)
                                         .toObject();
    // Server asks them with input_required results
    QVERIFY(capabilities.contains("elicitation"_L1));
    QVERIFY(capabilities.contains("roots"_L1));
    // No session: roots list change is not notified
    manager.setRoots({TextAutoGenerateTextMcpProtocolCore::McpProtocolRoot()});
    QTest::qWait(100);
    QCOMPARE(postedMessages(fakeServer, u"notifications/roots/list_changed"_s).count(), 0);
}

void McpProtocolClientProtocolManagerTest::shouldStopWhenNoProtocolVersionIsSupported()
{
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createDiscoverHandler([](const QJsonObject &obj, QTcpSocket *socket) {
        sendJson(socket, result(obj.value("id"_L1), discoverResult({u"2099-01-01"_s})));
    }));
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    const QSignalSpy errorSpy(&manager, &McpProtocolClientProtocolManager::error);
    const QSignalSpy finishedSpy(&manager, &McpProtocolClientProtocolManager::finished);
    manager.initializeClient();
    QTRY_COMPARE(errorSpy.count(), 1);
    QTRY_COMPARE(finishedSpy.count(), 1);
    QVERIFY(!manager.isInitialized());
    QCOMPARE(postedMessages(fakeServer, u"initialize"_s).count(), 0);
}

void McpProtocolClientProtocolManagerTest::shouldInitializeWithRequestedProtocolVersion()
{
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createHandler());
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    QCOMPARE(manager.protocolVersion(), TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::ProtocolVersion::Unknown);
    manager.setProtocolVersion(TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::ProtocolVersion::V2025_06_18);
    QCOMPARE(manager.protocolVersion(), TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::ProtocolVersion::V2025_06_18);
    const QSignalSpy errorSpy(&manager, &McpProtocolClientProtocolManager::error);
    initialize(manager);
    // Older protocol: server is not probed with server/discover
    QCOMPARE(postedMessages(fakeServer, u"server/discover"_s).count(), 0);
    const QList<QJsonObject> messages = postedMessages(fakeServer, u"initialize"_s);
    QCOMPARE(messages.count(), 1);
    QCOMPARE(messages.constFirst().value("params"_L1).toObject().value("protocolVersion"_L1).toString(), u"2025-06-18"_s);
    QCOMPARE(errorSpy.count(), 0);
}

void McpProtocolClientProtocolManagerTest::shouldStopWhenRequestedStatelessProtocolIsNotSupported()
{
    FakeMcpHttpServer fakeServer;
    // Server refuses server/discover
    fakeServer.setHandler(createHandler());
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    manager.setProtocolVersion(TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::ProtocolVersion::V2026_07_28);
    const QSignalSpy errorSpy(&manager, &McpProtocolClientProtocolManager::error);
    const QSignalSpy finishedSpy(&manager, &McpProtocolClientProtocolManager::finished);
    manager.initializeClient();
    QTRY_COMPARE(errorSpy.count(), 1);
    QTRY_COMPARE(finishedSpy.count(), 1);
    QVERIFY(!manager.isInitialized());
    QCOMPARE(postedMessages(fakeServer, u"server/discover"_s).count(), 1);
    // No fall back to initialize
    QCOMPARE(postedMessages(fakeServer, u"initialize"_s).count(), 0);
}

void McpProtocolClientProtocolManagerTest::shouldListenWithStatelessProtocol()
{
    using MethodType = McpProtocolClientProtocolManager::MethodType;
    QList<QPointer<QTcpSocket>> listenSockets;
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(
        createListenHandler(QJsonObject{{"tools"_L1, QJsonObject{{"listChanged"_L1, true}}}, {"resources"_L1, QJsonObject{{"subscribe"_L1, true}}}},
                            &listenSockets));
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    const QSignalSpy toolsListChangedSpy(&manager, &McpProtocolClientProtocolManager::toolsListChanged);
    const QSignalSpy resourceUpdatedSpy(&manager, &McpProtocolClientProtocolManager::resourceUpdated);
    const QSignalSpy receivedSpy(&manager, &McpProtocolClientProtocolManager::received);
    const QSignalSpy errorSpy(&manager, &McpProtocolClientProtocolManager::error);
    initialize(manager);
    QVERIFY(manager.isStateless());

    // Server announced list changes: client listens to them
    QTRY_COMPARE(listenSockets.count(), 1);
    QList<QJsonObject> listenRequests = postedMessages(fakeServer, u"subscriptions/listen"_s);
    QCOMPARE(listenRequests.count(), 1);
    QCOMPARE(listenFilter(listenRequests.at(0)), QJsonObject({{"toolsListChanged"_L1, true}}));
    QCOMPARE(listenRequests.at(0).value("params"_L1).toObject().value("_meta"_L1).toObject().value("io.modelcontextprotocol/protocolVersion"_L1).toString(),
             u"2026-07-28"_s);
    FakeMcpHttpServer::sendEvents(listenSockets.at(0),
                                  FakeMcpHttpServer::jsonEvent(QJsonObject{{"jsonrpc"_L1, u"2.0"_s}, {"method"_L1, u"notifications/tools/list_changed"_s}}));
    QTRY_COMPARE(toolsListChangedSpy.count(), 1);

    // Subscription changes filter: a new stream is opened, previous one is closed
    QCOMPARE(manager.unsubscribeResource(u"file:///a"_s), -1);
    const qint64 subscribeId = manager.subscribeResource(u"file:///a"_s);
    QVERIFY(subscribeId > 0);
    QTRY_COMPARE(listenSockets.count(), 2);
    listenRequests = postedMessages(fakeServer, u"subscriptions/listen"_s);
    QCOMPARE(listenFilter(listenRequests.at(1)), QJsonObject({{"toolsListChanged"_L1, true}, {"resourceSubscriptions"_L1, QJsonArray{u"file:///a"_s}}}));
    QTRY_VERIFY(isClosed(listenSockets.at(0)));
    // Response is emitted when server acknowledged new filter
    QTRY_COMPARE(receivedResponses(receivedSpy, MethodType::SubscribeResource).count(), 1);
    QCOMPARE(receivedResponses(receivedSpy, MethodType::SubscribeResource).constFirst().value("id"_L1).toInteger(), subscribeId);
    QVERIFY(receivedResponses(receivedSpy, MethodType::SubscribeResource).constFirst().contains("result"_L1));
    QVERIFY(postedMessages(fakeServer, u"resources/subscribe"_s).isEmpty());
    QVERIFY(postedMessages(fakeServer, u"notifications/cancelled"_s).isEmpty());

    FakeMcpHttpServer::sendEvents(listenSockets.at(1),
                                  FakeMcpHttpServer::jsonEvent(QJsonObject{{"jsonrpc"_L1, u"2.0"_s},
                                                                           {"method"_L1, u"notifications/resources/updated"_s},
                                                                           {"params"_L1, QJsonObject{{"uri"_L1, u"file:///a"_s}}}}));
    QTRY_COMPARE(resourceUpdatedSpy.count(), 1);
    QCOMPARE(resourceUpdatedSpy.at(0).at(0).toString(), u"file:///a"_s);

    const qint64 unsubscribeId = manager.unsubscribeResource(u"file:///a"_s);
    QVERIFY(unsubscribeId > 0);
    QTRY_COMPARE(listenSockets.count(), 3);
    QCOMPARE(listenFilter(postedMessages(fakeServer, u"subscriptions/listen"_s).at(2)), QJsonObject({{"toolsListChanged"_L1, true}}));
    QTRY_VERIFY(isClosed(listenSockets.at(1)));
    QTRY_COMPARE(receivedResponses(receivedSpy, MethodType::UnsubscribeResource).count(), 1);
    QCOMPARE(receivedResponses(receivedSpy, MethodType::UnsubscribeResource).constFirst().value("id"_L1).toInteger(), unsubscribeId);
    // Closing streams is not an error
    QCOMPARE(errorSpy.count(), 0);

    manager.stopClient();
    QTRY_VERIFY(isClosed(listenSockets.at(2)));
}

void McpProtocolClientProtocolManagerTest::shouldListenOnlyForSubscribedResources()
{
    using MethodType = McpProtocolClientProtocolManager::MethodType;
    QList<QPointer<QTcpSocket>> listenSockets;
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createListenHandler(QJsonObject{{"resources"_L1, QJsonObject{{"subscribe"_L1, true}}}}, &listenSockets));
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    const QSignalSpy receivedSpy(&manager, &McpProtocolClientProtocolManager::received);
    initialize(manager);
    // No list change announced: nothing to listen
    QTest::qWait(100);
    QVERIFY(postedMessages(fakeServer, u"subscriptions/listen"_s).isEmpty());

    QVERIFY(manager.subscribeResource(u"file:///a"_s) > 0);
    QTRY_COMPARE(listenSockets.count(), 1);
    QCOMPARE(listenFilter(postedMessages(fakeServer, u"subscriptions/listen"_s).at(0)),
             QJsonObject({{"resourceSubscriptions"_L1, QJsonArray{u"file:///a"_s}}}));
    QTRY_COMPARE(receivedResponses(receivedSpy, MethodType::SubscribeResource).count(), 1);

    // Last resource unsubscribed: stream is closed, no new stream
    const qint64 unsubscribeId = manager.unsubscribeResource(u"file:///a"_s);
    QVERIFY(unsubscribeId > 0);
    QTRY_COMPARE(receivedResponses(receivedSpy, MethodType::UnsubscribeResource).count(), 1);
    QCOMPARE(receivedResponses(receivedSpy, MethodType::UnsubscribeResource).constFirst().value("id"_L1).toInteger(), unsubscribeId);
    QTRY_VERIFY(isClosed(listenSockets.at(0)));
    QTest::qWait(100);
    QCOMPARE(postedMessages(fakeServer, u"subscriptions/listen"_s).count(), 1);
}

void McpProtocolClientProtocolManagerTest::shouldAnswerInputRequired()
{
    using MethodType = McpProtocolClientProtocolManager::MethodType;
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createStatelessHandler([](const QJsonObject &obj, QTcpSocket *socket) {
        const QJsonObject params = obj.value("params"_L1).toObject();
        if (!params.contains("inputResponses"_L1)) {
            const QJsonObject inputRequests{{"name"_L1, nameElicitation}, {"roots"_L1, QJsonObject{{"method"_L1, u"roots/list"_s}}}};
            sendJson(socket, result(obj.value("id"_L1), inputRequiredResult(inputRequests, u"state-1"_s)));
            return;
        }
        const QJsonObject content{{"type"_L1, u"text"_s}, {"text"_L1, u"done"_s}};
        sendJson(socket, result(obj.value("id"_L1), QJsonObject{{"resultType"_L1, u"complete"_s}, {"content"_L1, QJsonArray{content}}}));
    }));
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    manager.setElicitationSupported(true);
    manager.setRootsSupported(true);
    TextAutoGenerateTextMcpProtocolCore::McpProtocolRoot root;
    root.setUri(u"file:///home/user/project"_s);
    manager.setRoots({root});
    QList<TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::RequestId> elicitationIds;
    connect(&manager,
            &McpProtocolClientProtocolManager::elicitationRequested,
            &manager,
            [&manager, &elicitationIds](const TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::RequestId &id,
                                        const TextAutoGenerateTextMcpProtocolCore::McpProtocolElicitRequest &request) {
                QVERIFY(std::holds_alternative<TextAutoGenerateTextMcpProtocolCore::McpProtocolElicitRequestFormParams>(request.params()));
                elicitationIds.append(id);
                TextAutoGenerateTextMcpProtocolCore::McpProtocolElicitResult elicitResult;
                elicitResult.setAction(TextAutoGenerateTextMcpProtocolCore::McpProtocolElicitResult::Action::Accept);
                elicitResult.setContent(QMap<QString, TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::ElicitResultContentValue>{{u"name"_s, u"Bob"_s}});
                manager.respondToElicitation(id, elicitResult);
            });
    initialize(manager);
    QVERIFY(manager.isStateless());

    const QSignalSpy receivedSpy(&manager, &McpProtocolClientProtocolManager::received);
    const qint64 callId = manager.callTool(u"tool"_s, QJsonObject{{"arg"_L1, 1}});
    QVERIFY(callId > 0);
    QTRY_COMPARE(receivedResponses(receivedSpy, MethodType::CallTool).count(), 1);
    // Only final response is emitted, with id returned by callTool()
    const QJsonObject response = receivedResponses(receivedSpy, MethodType::CallTool).constFirst();
    QCOMPARE(response.value("id"_L1).toInteger(), callId);
    QCOMPARE(response.value("result"_L1).toObject().value("content"_L1).toArray().at(0).toObject().value("text"_L1).toString(), u"done"_s);
    QCOMPARE(elicitationIds.count(), 1);

    // Request is sent again with a new id, answers and request state
    const QList<QJsonObject> calls = postedMessages(fakeServer, u"tools/call"_s);
    QCOMPARE(calls.count(), 2);
    const qint64 retryId = calls.at(1).value("id"_L1).toInteger();
    QVERIFY(retryId != callId);
    const QJsonObject params = calls.at(1).value("params"_L1).toObject();
    QCOMPARE(params.value("name"_L1).toString(), u"tool"_s);
    QCOMPARE(params.value("arguments"_L1).toObject(), QJsonObject({{"arg"_L1, 1}}));
    QCOMPARE(params.value("requestState"_L1).toString(), u"state-1"_s);
    const QJsonObject inputResponses = params.value("inputResponses"_L1).toObject();
    QCOMPARE(inputResponses.value("name"_L1).toObject().value("action"_L1).toString(), u"accept"_s);
    QCOMPARE(inputResponses.value("name"_L1).toObject().value("content"_L1).toObject().value("name"_L1).toString(), u"Bob"_s);
    QCOMPARE(inputResponses.value("roots"_L1).toObject().value("roots"_L1).toArray().at(0).toObject().value("uri"_L1).toString(),
             u"file:///home/user/project"_s);
    const QJsonObject meta = params.value("_meta"_L1).toObject();
    QCOMPARE(meta.value("progressToken"_L1).toInteger(), retryId);
    QCOMPARE(meta.value("io.modelcontextprotocol/protocolVersion"_L1).toString(), u"2026-07-28"_s);
    // No JSON-RPC response is posted: answers are in the new request
    QVERIFY(serverRequestResponse(fakeServer).isEmpty());
    for (const auto &request : fakeServer.requests("POST")) {
        QVERIFY(request.json().contains("method"_L1));
    }
}

void McpProtocolClientProtocolManagerTest::shouldCancelRequestWaitingForInput()
{
    using RequestId = TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::RequestId;
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createStatelessHandler([](const QJsonObject &obj, QTcpSocket *socket) {
        sendJson(socket, result(obj.value("id"_L1), inputRequiredResult(QJsonObject{{"name"_L1, nameElicitation}}, u"state"_s)));
    }));
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    manager.setElicitationSupported(true);
    QList<RequestId> elicitationIds;
    connect(&manager,
            &McpProtocolClientProtocolManager::elicitationRequested,
            &manager,
            [&elicitationIds](const RequestId &id, const TextAutoGenerateTextMcpProtocolCore::McpProtocolElicitRequest &) {
                elicitationIds.append(id);
            });
    const QSignalSpy cancelledSpy(&manager, &McpProtocolClientProtocolManager::userRequestCancelled);
    initialize(manager);
    const QSignalSpy receivedSpy(&manager, &McpProtocolClientProtocolManager::received);
    const qint64 callId = manager.callTool(u"tool"_s);
    QTRY_COMPARE(elicitationIds.count(), 1);
    // Request doesn't time out while user answers
    manager.cancelRequest(callId);
    QCOMPARE(cancelledSpy.count(), 1);
    QCOMPARE(cancelledSpy.at(0).at(0).value<RequestId>(), elicitationIds.constFirst());
    // Answer after cancel is ignored
    TextAutoGenerateTextMcpProtocolCore::McpProtocolElicitResult elicitResult;
    elicitResult.setAction(TextAutoGenerateTextMcpProtocolCore::McpProtocolElicitResult::Action::Cancel);
    manager.respondToElicitation(elicitationIds.constFirst(), elicitResult);
    QTest::qWait(100);
    QCOMPARE(postedMessages(fakeServer, u"tools/call"_s).count(), 1);
    QCOMPARE(receivedResponses(receivedSpy, McpProtocolClientProtocolManager::MethodType::CallTool).count(), 0);
}

void McpProtocolClientProtocolManagerTest::shouldStopWhenServerAlwaysRequiresInput()
{
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createStatelessHandler([](const QJsonObject &obj, QTcpSocket *socket) {
        // Only request state: client sends request again immediately
        sendJson(socket, result(obj.value("id"_L1), inputRequiredResult({}, u"state"_s)));
    }));
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    initialize(manager);
    const QSignalSpy receivedSpy(&manager, &McpProtocolClientProtocolManager::received);
    const qint64 callId = manager.callTool(u"tool"_s);
    QTRY_COMPARE(receivedResponses(receivedSpy, McpProtocolClientProtocolManager::MethodType::CallTool).count(), 1);
    const QJsonObject response = receivedResponses(receivedSpy, McpProtocolClientProtocolManager::MethodType::CallTool).constFirst();
    QCOMPARE(response.value("id"_L1).toInteger(), callId);
    QVERIFY(response.contains("error"_L1));
    QCOMPARE(postedMessages(fakeServer, u"tools/call"_s).count(), 11);
}

void McpProtocolClientProtocolManagerTest::shouldSendRawRequest()
{
    using MethodType = McpProtocolClientProtocolManager::MethodType;
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createHandler(u"2025-11-25"_s, [](const QJsonObject &obj, QTcpSocket *socket) {
        // Page with a cursor: raw response must not be paginated
        sendJson(socket, result(obj.value("id"_L1), QJsonObject{{"tools"_L1, QJsonArray{}}, {"nextCursor"_L1, u"next"_s}}));
    }));
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    const QJsonObject request{{"method"_L1, u"tools/list"_s}, {"id"_L1, u"foo"_s}};
    // Client not started
    QCOMPARE(manager.sendRawRequest(request), -1);
    initialize(manager);
    QCOMPARE(manager.sendRawRequest({}), -1);
    QCOMPARE(manager.sendRawRequest(QJsonObject{{"method"_L1, u""_s}}), -1);
    QCOMPARE(manager.executeAction(MethodType::RawRequest), -1);

    const QSignalSpy receivedSpy(&manager, &McpProtocolClientProtocolManager::received);
    const qint64 identifier = manager.sendRawRequest(request);
    QVERIFY(identifier > 0);
    QTRY_COMPARE(receivedSpy.count(), 1);
    QCOMPARE(receivedSpy.at(0).at(1).value<MethodType>(), MethodType::RawRequest);
    const QJsonObject response = receivedSpy.at(0).at(0).toJsonObject();
    QCOMPARE(response.value("id"_L1).toInteger(), identifier);
    QCOMPARE(response.value("result"_L1).toObject().value("nextCursor"_L1).toString(), u"next"_s);

    const QList<QJsonObject> messages = postedMessages(fakeServer, u"tools/list"_s);
    QCOMPARE(messages.count(), 1);
    QCOMPARE(messages.constFirst().value("id"_L1).toInteger(), identifier);
    QCOMPARE(messages.constFirst().value("jsonrpc"_L1).toString(), u"2.0"_s);
}

void McpProtocolClientProtocolManagerTest::shouldAnnounceTasksExtension()
{
    const QJsonObject tasksExtension{{"io.modelcontextprotocol/tasks"_L1, QJsonObject{}}};
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createStatelessHandler([](const QJsonObject &obj, QTcpSocket *socket) {
        sendJson(socket, result(obj.value("id"_L1), QJsonObject{{"resultType"_L1, u"complete"_s}, {"content"_L1, QJsonArray{}}}));
    }));
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    QVERIFY(!manager.tasksSupported());
    manager.setTasksSupported(true);
    QVERIFY(manager.tasksSupported());
    initialize(manager);
    QVERIFY(manager.isStateless());
    const QSignalSpy receivedSpy(&manager, &McpProtocolClientProtocolManager::received);
    QVERIFY(manager.callTool(u"tool"_s) > 0);
    QTRY_COMPARE(receivedResponses(receivedSpy, McpProtocolClientProtocolManager::MethodType::CallTool).count(), 1);
    // Extension is announced in each request
    QCOMPARE(requestClientCapabilities(postedMessages(fakeServer, u"server/discover"_s).constFirst()).value("extensions"_L1).toObject(), tasksExtension);
    QCOMPARE(requestClientCapabilities(postedMessages(fakeServer, u"tools/call"_s).constFirst()).value("extensions"_L1).toObject(), tasksExtension);

    // Not announced by default
    FakeMcpHttpServer defaultServer;
    defaultServer.setHandler(createStatelessHandler([](const QJsonObject &obj, QTcpSocket *socket) {
        sendJson(socket, result(obj.value("id"_L1), QJsonObject{{"resultType"_L1, u"complete"_s}, {"content"_L1, QJsonArray{}}}));
    }));
    McpProtocolClientProtocolManager defaultManager(createServer(defaultServer));
    initialize(defaultManager);
    QVERIFY(!requestClientCapabilities(postedMessages(defaultServer, u"server/discover"_s).constFirst()).contains("extensions"_L1));

    // Extensions are not negotiated with initialize (protocol 2025-11-25)
    FakeMcpHttpServer olderServer;
    olderServer.setHandler(createHandler());
    McpProtocolClientProtocolManager olderManager(createServer(olderServer));
    olderManager.setTasksSupported(true);
    initialize(olderManager);
    QVERIFY(!olderManager.isStateless());
    const QJsonObject initializeRequest = postedMessages(olderServer, u"initialize"_s).constFirst();
    QVERIFY(!initializeRequest.value("params"_L1).toObject().value("capabilities"_L1).toObject().contains("extensions"_L1));
}

void McpProtocolClientProtocolManagerTest::shouldPollTaskUntilCompleted()
{
    using MethodType = McpProtocolClientProtocolManager::MethodType;
    int polls = 0;
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createTaskHandler(
        [](const QJsonObject &obj, QTcpSocket *socket) {
            sendJson(socket, result(obj.value("id"_L1), createTaskResult()));
        },
        [&polls](const QJsonObject &obj, QTcpSocket *socket) {
            ++polls;
            if (polls == 1) {
                sendJson(socket, result(obj.value("id"_L1), taskResult(u"working"_s, QJsonObject{{"statusMessage"_L1, u"Searching"_s}})));
            } else {
                sendJson(socket, result(obj.value("id"_L1), taskResult(u"completed"_s, QJsonObject{{"result"_L1, doneResult}})));
            }
        }));
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    manager.setTasksSupported(true);
    initialize(manager);
    const QSignalSpy receivedSpy(&manager, &McpProtocolClientProtocolManager::received);
    const QSignalSpy statusSpy(&manager, &McpProtocolClientProtocolManager::taskStatusChanged);
    const qint64 callId = manager.callTool(u"tool"_s, QJsonObject{{"arg"_L1, 1}});
    QVERIFY(callId > 0);
    QTRY_COMPARE(receivedResponses(receivedSpy, MethodType::CallTool).count(), 1);
    // Final result is emitted with id returned by callTool()
    const QJsonObject response = receivedResponses(receivedSpy, MethodType::CallTool).constFirst();
    QCOMPARE(response.value("id"_L1).toInteger(), callId);
    QCOMPARE(response.value("result"_L1).toObject(), doneResult);
    QCOMPARE(polls, 2);
    // Internal requests are not emitted
    QVERIFY(receivedResponses(receivedSpy, MethodType::GetTask).isEmpty());

    // Created (working), working with message, completed
    QCOMPARE(statusSpy.count(), 3);
    for (const QList<QVariant> &args : statusSpy) {
        QCOMPARE(args.at(0).toLongLong(), callId);
    }
    const auto lastTask = statusSpy.at(2).at(1).value<TextAutoGenerateTextMcpProtocolCore::McpProtocolDetailedTask>();
    QCOMPARE(lastTask.status(), TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::TaskStatus::Completed);
    QCOMPARE(statusSpy.at(1).at(1).value<TextAutoGenerateTextMcpProtocolCore::McpProtocolDetailedTask>().statusMessage(), u"Searching"_s);

    // tasks/get is routed with task id and announces extension
    const QList<FakeMcpHttpServer::Request> getRequests = postedRequests(fakeServer, u"tasks/get"_s);
    QCOMPARE(getRequests.count(), 2);
    for (const auto &request : getRequests) {
        QCOMPARE(request.json().value("params"_L1).toObject().value("taskId"_L1).toString(), u"task-1"_s);
        QCOMPARE(request.header("Mcp-Method"), "tasks/get"_ba);
        QCOMPARE(request.header("Mcp-Name"), "task-1"_ba);
        QVERIFY(requestClientCapabilities(request.json()).value("extensions"_L1).toObject().contains("io.modelcontextprotocol/tasks"_L1));
    }
    QCOMPARE(postedMessages(fakeServer, u"tools/call"_s).count(), 1);
}

void McpProtocolClientProtocolManagerTest::shouldAnswerTaskInputRequests()
{
    using RequestId = TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::RequestId;
    int polls = 0;
    int updates = 0;
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createTaskHandler(
        [](const QJsonObject &obj, QTcpSocket *socket) {
            sendJson(socket, result(obj.value("id"_L1), createTaskResult()));
        },
        [&polls, &updates](const QJsonObject &obj, QTcpSocket *socket) {
            const QString method = obj.value("method"_L1).toString();
            if (method == "tasks/update"_L1) {
                ++updates;
                sendJson(socket, result(obj.value("id"_L1), QJsonObject{{"resultType"_L1, u"complete"_s}}));
                return;
            }
            ++polls;
            // Same input request is returned once more after update: it must not be asked again
            if (updates == 0 || polls == 2) {
                sendJson(
                    socket,
                    result(obj.value("id"_L1), taskResult(u"input_required"_s, QJsonObject{{"inputRequests"_L1, QJsonObject{{"name"_L1, nameElicitation}}}})));
            } else {
                sendJson(socket, result(obj.value("id"_L1), taskResult(u"completed"_s, QJsonObject{{"result"_L1, doneResult}})));
            }
        }));
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    manager.setTasksSupported(true);
    manager.setElicitationSupported(true);
    QList<RequestId> elicitationIds;
    connect(&manager,
            &McpProtocolClientProtocolManager::elicitationRequested,
            &manager,
            [&manager, &elicitationIds](const RequestId &id, const TextAutoGenerateTextMcpProtocolCore::McpProtocolElicitRequest &) {
                elicitationIds.append(id);
                TextAutoGenerateTextMcpProtocolCore::McpProtocolElicitResult elicitResult;
                elicitResult.setAction(TextAutoGenerateTextMcpProtocolCore::McpProtocolElicitResult::Action::Accept);
                elicitResult.setContent(QMap<QString, TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::ElicitResultContentValue>{{u"name"_s, u"Bob"_s}});
                manager.respondToElicitation(id, elicitResult);
            });
    initialize(manager);
    const QSignalSpy receivedSpy(&manager, &McpProtocolClientProtocolManager::received);
    const qint64 callId = manager.callTool(u"tool"_s);
    QTRY_COMPARE(receivedResponses(receivedSpy, McpProtocolClientProtocolManager::MethodType::CallTool).count(), 1);
    const QJsonObject response = receivedResponses(receivedSpy, McpProtocolClientProtocolManager::MethodType::CallTool).constFirst();
    QCOMPARE(response.value("id"_L1).toInteger(), callId);
    QCOMPARE(response.value("result"_L1).toObject(), doneResult);
    QCOMPARE(elicitationIds.count(), 1);
    QCOMPARE(updates, 1);
    QCOMPARE(polls, 3);

    // Answers are sent with tasks/update, request is not sent again
    const QList<FakeMcpHttpServer::Request> updateRequests = postedRequests(fakeServer, u"tasks/update"_s);
    QCOMPARE(updateRequests.count(), 1);
    QCOMPARE(updateRequests.constFirst().header("Mcp-Name"), "task-1"_ba);
    const QJsonObject params = updateRequests.constFirst().json().value("params"_L1).toObject();
    QCOMPARE(params.value("taskId"_L1).toString(), u"task-1"_s);
    const QJsonObject answer = params.value("inputResponses"_L1).toObject().value("name"_L1).toObject();
    QCOMPARE(answer.value("action"_L1).toString(), u"accept"_s);
    QCOMPARE(answer.value("content"_L1).toObject().value("name"_L1).toString(), u"Bob"_s);
    QCOMPARE(postedMessages(fakeServer, u"tools/call"_s).count(), 1);
    QVERIFY(serverRequestResponse(fakeServer).isEmpty());
}

void McpProtocolClientProtocolManagerTest::shouldCancelTask()
{
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createTaskHandler(
        [](const QJsonObject &obj, QTcpSocket *socket) {
            sendJson(socket, result(obj.value("id"_L1), createTaskResult()));
        },
        [](const QJsonObject &obj, QTcpSocket *socket) {
            if (obj.value("method"_L1).toString() == "tasks/cancel"_L1) {
                sendJson(socket, result(obj.value("id"_L1), QJsonObject{{"resultType"_L1, u"complete"_s}}));
                return;
            }
            sendJson(socket, result(obj.value("id"_L1), taskResult(u"working"_s)));
        }));
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    manager.setTasksSupported(true);
    initialize(manager);
    const QSignalSpy receivedSpy(&manager, &McpProtocolClientProtocolManager::received);
    const qint64 callId = manager.callTool(u"tool"_s);
    QTRY_VERIFY(!postedMessages(fakeServer, u"tasks/get"_s).isEmpty());
    manager.cancelRequest(callId, u"Cancelled by user"_s);
    QTRY_COMPARE(postedMessages(fakeServer, u"tasks/cancel"_s).count(), 1);
    const FakeMcpHttpServer::Request cancelRequest = postedRequests(fakeServer, u"tasks/cancel"_s).constFirst();
    QCOMPARE(cancelRequest.json().value("params"_L1).toObject().value("taskId"_L1).toString(), u"task-1"_s);
    QCOMPARE(cancelRequest.header("Mcp-Name"), "task-1"_ba);
    // Task is not polled anymore, caller doesn't receive response
    const qsizetype polls = postedMessages(fakeServer, u"tasks/get"_s).count();
    QTest::qWait(300);
    QCOMPARE(postedMessages(fakeServer, u"tasks/get"_s).count(), polls);
    QVERIFY(receivedResponses(receivedSpy, McpProtocolClientProtocolManager::MethodType::CallTool).isEmpty());
    QVERIFY(postedMessages(fakeServer, u"notifications/cancelled"_s).isEmpty());
}

void McpProtocolClientProtocolManagerTest::shouldReportFailedTask()
{
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createTaskHandler(
        [](const QJsonObject &obj, QTcpSocket *socket) {
            sendJson(socket, result(obj.value("id"_L1), createTaskResult()));
        },
        [](const QJsonObject &obj, QTcpSocket *socket) {
            const QJsonObject error{{"code"_L1, -32603}, {"message"_L1, u"API rate limit exceeded"_s}};
            sendJson(socket,
                     result(obj.value("id"_L1), taskResult(u"failed"_s, QJsonObject{{"statusMessage"_L1, u"Tool execution failed"_s}, {"error"_L1, error}})));
        }));
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    manager.setTasksSupported(true);
    initialize(manager);
    const QSignalSpy receivedSpy(&manager, &McpProtocolClientProtocolManager::received);
    const qint64 callId = manager.callTool(u"tool"_s);
    QTRY_COMPARE(receivedResponses(receivedSpy, McpProtocolClientProtocolManager::MethodType::CallTool).count(), 1);
    const QJsonObject response = receivedResponses(receivedSpy, McpProtocolClientProtocolManager::MethodType::CallTool).constFirst();
    QCOMPARE(response.value("id"_L1).toInteger(), callId);
    QCOMPARE(response.value("error"_L1).toObject().value("code"_L1).toInt(), -32603);
    QCOMPARE(response.value("error"_L1).toObject().value("message"_L1).toString(), u"API rate limit exceeded"_s);
    // Failed task is not cancelled
    QVERIFY(postedMessages(fakeServer, u"tasks/cancel"_s).isEmpty());
}

void McpProtocolClientProtocolManagerTest::shouldFailWhenTaskIsNotFound()
{
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createTaskHandler(
        [](const QJsonObject &obj, QTcpSocket *socket) {
            sendJson(socket, result(obj.value("id"_L1), createTaskResult()));
        },
        [](const QJsonObject &obj, QTcpSocket *socket) {
            sendJson(socket,
                     QJsonObject{{"jsonrpc"_L1, u"2.0"_s},
                                 {"id"_L1, obj.value("id"_L1)},
                                 {"error"_L1, QJsonObject{{"code"_L1, -32602}, {"message"_L1, u"Failed to retrieve task: Task has expired"_s}}}});
        }));
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    manager.setTasksSupported(true);
    initialize(manager);
    const QSignalSpy receivedSpy(&manager, &McpProtocolClientProtocolManager::received);
    const qint64 callId = manager.callTool(u"tool"_s);
    QTRY_COMPARE(receivedResponses(receivedSpy, McpProtocolClientProtocolManager::MethodType::CallTool).count(), 1);
    const QJsonObject response = receivedResponses(receivedSpy, McpProtocolClientProtocolManager::MethodType::CallTool).constFirst();
    QCOMPARE(response.value("id"_L1).toInteger(), callId);
    QCOMPARE(response.value("error"_L1).toObject().value("code"_L1).toInt(), -32602);
    // Not a temporary error: no retry
    QTest::qWait(200);
    QCOMPARE(postedMessages(fakeServer, u"tasks/get"_s).count(), 1);
}

void McpProtocolClientProtocolManagerTest::shouldRetryTaskPollAfterError()
{
    int polls = 0;
    FakeMcpHttpServer fakeServer;
    fakeServer.setHandler(createTaskHandler(
        [](const QJsonObject &obj, QTcpSocket *socket) {
            sendJson(socket, result(obj.value("id"_L1), createTaskResult()));
        },
        [&polls](const QJsonObject &obj, QTcpSocket *socket) {
            if (++polls == 1) {
                sendJson(socket,
                         QJsonObject{{"jsonrpc"_L1, u"2.0"_s},
                                     {"id"_L1, obj.value("id"_L1)},
                                     {"error"_L1, QJsonObject{{"code"_L1, -32603}, {"message"_L1, u"Internal error"_s}}}});
                return;
            }
            sendJson(socket, result(obj.value("id"_L1), taskResult(u"completed"_s, QJsonObject{{"result"_L1, doneResult}})));
        }));
    McpProtocolClientProtocolManager manager(createServer(fakeServer));
    manager.setTasksSupported(true);
    initialize(manager);
    const QSignalSpy receivedSpy(&manager, &McpProtocolClientProtocolManager::received);
    const qint64 callId = manager.callTool(u"tool"_s);
    QTRY_COMPARE(receivedResponses(receivedSpy, McpProtocolClientProtocolManager::MethodType::CallTool).count(), 1);
    const QJsonObject response = receivedResponses(receivedSpy, McpProtocolClientProtocolManager::MethodType::CallTool).constFirst();
    QCOMPARE(response.value("id"_L1).toInteger(), callId);
    QCOMPARE(response.value("result"_L1).toObject(), doneResult);
    QCOMPARE(polls, 2);
}

#include "moc_mcpprotocolclientprotocolmanagertest.cpp"
