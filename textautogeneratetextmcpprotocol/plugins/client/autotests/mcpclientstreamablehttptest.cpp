/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "mcpclientstreamablehttptest.h"
#include "fakemcphttpserver.h"
#include "streamablehttp/mcpclientstreamablehttpplugininterface.h"
#include <QJsonDocument>
#include <QSignalSpy>
#include <QTcpSocket>
#include <QTest>
#include <algorithm>
using namespace Qt::Literals::StringLiterals;
QTEST_GUILESS_MAIN(McpClientStreamableHttpTest)

namespace
{
const QByteArray sessionId = "session-42"_ba;

QJsonObject jsonRequest(const QString &method, int id)
{
    return QJsonObject{{"jsonrpc"_L1, u"2.0"_s}, {"id"_L1, id}, {"method"_L1, method}};
}

QJsonObject result(const QJsonValue &id, const QJsonObject &result = {})
{
    return QJsonObject{{"jsonrpc"_L1, u"2.0"_s}, {"id"_L1, id}, {"result"_L1, result}};
}

QJsonObject initializeResult(const QJsonValue &id)
{
    return result(id,
                  QJsonObject{{"protocolVersion"_L1, u"2025-11-25"_s},
                              {"capabilities"_L1, QJsonObject{}},
                              {"serverInfo"_L1, QJsonObject{{"name"_L1, u"fake"_s}, {"version"_L1, u"1"_s}}}});
}

// Answer initialize and notifications, GET stream is not supported (405)
bool handleDefault(const FakeMcpHttpServer::Request &request, QTcpSocket *socket)
{
    if (request.method == "GET") {
        FakeMcpHttpServer::sendResponse(socket, 405);
        return true;
    }
    if (request.method == "DELETE") {
        FakeMcpHttpServer::sendResponse(socket, 200);
        return true;
    }
    const QJsonObject obj = request.json();
    if (obj.value("method"_L1).toString() == "initialize"_L1) {
        FakeMcpHttpServer::sendResponse(socket,
                                        200,
                                        "application/json",
                                        QJsonDocument(initializeResult(obj.value("id"_L1))).toJson(QJsonDocument::Compact),
                                        {{"Mcp-Session-Id"_ba, sessionId}});
        return true;
    }
    if (!obj.contains("id"_L1)) {
        // Notification
        FakeMcpHttpServer::sendResponse(socket, 202);
        return true;
    }
    return false;
}

void initialize(McpClientStreamableHttpPluginInterface &client, FakeMcpHttpServer &server)
{
    TextAutoGenerateTextMcpProtocolCore::McpProtocolSettings settings;
    settings.setServerUrl(server.url(u"/mcp"_s));
    settings.setHeaders({u"Authorization: Bearer token"_s});
    client.setSettings(settings);
    QSignalSpy startedSpy(&client, &McpClientStreamableHttpPluginInterface::started);
    QSignalSpy receivedSpy(&client, &McpClientStreamableHttpPluginInterface::received);
    client.start();
    QCOMPARE(startedSpy.count(), 1);
    client.send(jsonRequest(u"initialize"_s, 1));
    // Event stream can send messages just after initialize
    QTRY_VERIFY(receivedSpy.count() >= 1);
    QCOMPARE(receivedSpy.at(0).at(0).toJsonObject().value("id"_L1).toInt(), 1);
}

// Request using stateless protocol (2026-07-28): version is sent in "_meta"
QJsonObject statelessRequest(const QString &method, int id, const QJsonObject &params = {})
{
    QJsonObject p = params;
    p.insert("_meta"_L1, QJsonObject{{"io.modelcontextprotocol/protocolVersion"_L1, u"2026-07-28"_s}});
    return QJsonObject{{"jsonrpc"_L1, u"2.0"_s}, {"id"_L1, id}, {"method"_L1, method}, {"params"_L1, p}};
}

QList<QJsonObject> receivedMessages(const QSignalSpy &spy)
{
    QList<QJsonObject> messages;
    for (const auto &args : spy) {
        messages.append(args.at(0).toJsonObject());
    }
    return messages;
}
}

McpClientStreamableHttpTest::McpClientStreamableHttpTest(QObject *parent)
    : QObject{parent}
{
}

void McpClientStreamableHttpTest::shouldNotStartWithInvalidUrl()
{
    McpClientStreamableHttpPluginInterface client;
    TextAutoGenerateTextMcpProtocolCore::McpProtocolSettings settings;
    settings.setServerUrl(QUrl(u"ftp://foo"_s));
    client.setSettings(settings);
    QSignalSpy startedSpy(&client, &McpClientStreamableHttpPluginInterface::started);
    QSignalSpy errorSpy(&client, &McpClientStreamableHttpPluginInterface::error);
    QSignalSpy finishedSpy(&client, &McpClientStreamableHttpPluginInterface::finished);
    client.start();
    QCOMPARE(startedSpy.count(), 0);
    QCOMPARE(errorSpy.count(), 1);
    QCOMPARE(finishedSpy.count(), 1);
}

void McpClientStreamableHttpTest::shouldUseSessionAndProtocolVersion()
{
    FakeMcpHttpServer server;
    server.setHandler([](const FakeMcpHttpServer::Request &request, QTcpSocket *socket) {
        if (handleDefault(request, socket)) {
            return;
        }
        // Answer in a SSE stream, with a server request before response
        const QJsonObject ping = jsonRequest(u"ping"_s, 99);
        FakeMcpHttpServer::sendEventStream(socket, FakeMcpHttpServer::jsonEvent(ping) + FakeMcpHttpServer::jsonEvent(result(request.json().value("id"_L1))));
    });
    McpClientStreamableHttpPluginInterface client;
    initialize(client, server);
    QSignalSpy receivedSpy(&client, &McpClientStreamableHttpPluginInterface::received);
    client.send(QJsonObject{{"jsonrpc"_L1, u"2.0"_s}, {"method"_L1, u"notifications/initialized"_s}});
    client.send(jsonRequest(u"tools/list"_s, 2));
    QTRY_COMPARE(receivedSpy.count(), 2);
    const QList<QJsonObject> messages = receivedMessages(receivedSpy);
    QCOMPARE(messages.at(0).value("method"_L1).toString(), u"ping"_s);
    QCOMPARE(messages.at(1).value("id"_L1).toInt(), 2);

    const auto posts = server.requests("POST");
    QCOMPARE(posts.count(), 3);
    // initialize: no session yet
    QVERIFY(posts.at(0).header("Mcp-Session-Id").isEmpty());
    QVERIFY(posts.at(0).header("MCP-Protocol-Version").isEmpty());
    for (const auto &post : posts) {
        QCOMPARE(post.header("Accept"), "application/json, text/event-stream"_ba);
        QCOMPARE(post.header("Content-Type"), "application/json"_ba);
        QCOMPARE(post.header("Authorization"), "Bearer token"_ba);
    }
    for (qsizetype i = 1; i < posts.count(); ++i) {
        QCOMPARE(posts.at(i).header("Mcp-Session-Id"), sessionId);
        QCOMPARE(posts.at(i).header("MCP-Protocol-Version"), "2025-11-25"_ba);
    }
}

void McpClientStreamableHttpTest::shouldResumeInterruptedStream()
{
    FakeMcpHttpServer server;
    QJsonValue pendingId;
    server.setHandler([&pendingId](const FakeMcpHttpServer::Request &request, QTcpSocket *socket) {
        if (request.method == "GET" && request.header("Last-Event-ID") == "event-1") {
            FakeMcpHttpServer::sendEventStream(socket, FakeMcpHttpServer::jsonEvent(result(pendingId), "event-2"));
            return;
        }
        if (handleDefault(request, socket)) {
            return;
        }
        // Close stream before sending response
        pendingId = request.json().value("id"_L1);
        const QJsonObject progress{{"jsonrpc"_L1, u"2.0"_s}, {"method"_L1, u"notifications/progress"_s}};
        FakeMcpHttpServer::sendEventStream(socket, "retry: 10\n" + FakeMcpHttpServer::jsonEvent(progress, "event-1"));
    });
    McpClientStreamableHttpPluginInterface client;
    initialize(client, server);
    QSignalSpy receivedSpy(&client, &McpClientStreamableHttpPluginInterface::received);
    QSignalSpy errorSpy(&client, &McpClientStreamableHttpPluginInterface::error);
    client.send(jsonRequest(u"tools/list"_s, 2));
    QTRY_COMPARE(receivedSpy.count(), 2);
    const QList<QJsonObject> messages = receivedMessages(receivedSpy);
    QCOMPARE(messages.at(0).value("method"_L1).toString(), u"notifications/progress"_s);
    QCOMPARE(messages.at(1), result(2));
    QCOMPARE(errorSpy.count(), 0);
}

void McpClientStreamableHttpTest::shouldCreateErrorResponseWhenStreamCantBeResumed()
{
    FakeMcpHttpServer server;
    server.setHandler([](const FakeMcpHttpServer::Request &request, QTcpSocket *socket) {
        if (handleDefault(request, socket)) {
            return;
        }
        // No event id: stream can't be resumed
        FakeMcpHttpServer::sendEventStream(socket, ": keep-alive\n\n");
    });
    McpClientStreamableHttpPluginInterface client;
    initialize(client, server);
    QSignalSpy receivedSpy(&client, &McpClientStreamableHttpPluginInterface::received);
    QSignalSpy errorSpy(&client, &McpClientStreamableHttpPluginInterface::error);
    client.send(QJsonObject{{"jsonrpc"_L1, u"2.0"_s}, {"id"_L1, u"string-id"_s}, {"method"_L1, u"tools/list"_s}});
    QTRY_COMPARE(receivedSpy.count(), 1);
    const QJsonObject response = receivedSpy.at(0).at(0).toJsonObject();
    QCOMPARE(response.value("id"_L1).toString(), u"string-id"_s);
    QCOMPARE(response.value("error"_L1).toObject().value("code"_L1).toInt(), -32000);
    QCOMPARE(errorSpy.count(), 1);
}

void McpClientStreamableHttpTest::shouldCreateErrorResponseWhenPostFailed()
{
    FakeMcpHttpServer server;
    server.setHandler([](const FakeMcpHttpServer::Request &request, QTcpSocket *socket) {
        if (handleDefault(request, socket)) {
            return;
        }
        FakeMcpHttpServer::sendResponse(socket, 500);
    });
    McpClientStreamableHttpPluginInterface client;
    initialize(client, server);
    QSignalSpy receivedSpy(&client, &McpClientStreamableHttpPluginInterface::received);
    client.send(jsonRequest(u"tools/list"_s, 2));
    QTRY_COMPARE(receivedSpy.count(), 1);
    const QJsonObject response = receivedSpy.at(0).at(0).toJsonObject();
    QCOMPARE(response.value("id"_L1).toInt(), 2);
    QCOMPARE(response.value("error"_L1).toObject().value("code"_L1).toInt(), -32000);
}

void McpClientStreamableHttpTest::shouldReportAuthorizationError_data()
{
    QTest::addColumn<int>("status");
    QTest::addColumn<QByteArray>("wwwAuthenticate");
    QTest::addColumn<QByteArray>("authToken");
    QTest::addColumn<QString>("expectedMessage");
    QTest::newRow("401-no-token") << 401 << "Bearer"_ba << QByteArray() << u"Authentication required: set an access token in the server settings."_s;
    QTest::newRow("401-oauth")
        << 401 << "Bearer resource_metadata=\"http://127.0.0.1/.well-known/oauth-protected-resource\""_ba << QByteArray()
        << u"Authentication required. The server uses OAuth authorization, which is not supported: set an access token in the server settings."_s;
    QTest::newRow("401-token") << 401 << "Bearer error=\"invalid_token\", error_description=\"Token expired\""_ba << "secret"_ba
                               << u"Authentication failed: the server rejected the access token. Server message: Token expired"_s;
    QTest::newRow("403-scope") << 403 << "Bearer error=\"insufficient_scope\", scope=\"tools:call\""_ba << "secret"_ba
                               << u"Access denied: the access token does not grant the required permissions (tools:call)."_s;
    QTest::newRow("403") << 403 << QByteArray() << "secret"_ba << u"Access denied by the server."_s;
}

void McpClientStreamableHttpTest::shouldReportAuthorizationError()
{
    QFETCH(int, status);
    QFETCH(QByteArray, wwwAuthenticate);
    QFETCH(QByteArray, authToken);
    QFETCH(QString, expectedMessage);
    FakeMcpHttpServer server;
    server.setHandler([status, wwwAuthenticate](const FakeMcpHttpServer::Request &request, QTcpSocket *socket) {
        QList<std::pair<QByteArray, QByteArray>> headers;
        if (!wwwAuthenticate.isEmpty()) {
            headers.append({"WWW-Authenticate"_ba, wwwAuthenticate});
        }
        FakeMcpHttpServer::sendResponse(socket, request.method == "DELETE" ? 200 : status, {}, {}, headers);
    });
    McpClientStreamableHttpPluginInterface client;
    TextAutoGenerateTextMcpProtocolCore::McpProtocolSettings settings;
    settings.setServerUrl(server.url(u"/mcp"_s));
    settings.setAuthToken(authToken);
    client.setSettings(settings);
    QSignalSpy errorSpy(&client, &McpClientStreamableHttpPluginInterface::error);
    QSignalSpy receivedSpy(&client, &McpClientStreamableHttpPluginInterface::received);
    client.start();
    client.send(jsonRequest(u"initialize"_s, 1));
    QTRY_COMPARE(receivedSpy.count(), 1);
    const QJsonObject response = receivedSpy.at(0).at(0).toJsonObject();
    QCOMPARE(response.value("id"_L1).toInt(), 1);
    QCOMPARE(response.value("error"_L1).toObject().value("message"_L1).toString(), expectedMessage);
    QCOMPARE(errorSpy.count(), 1);
    QCOMPARE(errorSpy.at(0).at(0).toString(), expectedMessage);
}

void McpClientStreamableHttpTest::shouldFinishWhenSessionExpired()
{
    FakeMcpHttpServer server;
    server.setHandler([](const FakeMcpHttpServer::Request &request, QTcpSocket *socket) {
        if (handleDefault(request, socket)) {
            return;
        }
        FakeMcpHttpServer::sendResponse(socket, 404);
    });
    McpClientStreamableHttpPluginInterface client;
    initialize(client, server);
    QSignalSpy errorSpy(&client, &McpClientStreamableHttpPluginInterface::error);
    QSignalSpy finishedSpy(&client, &McpClientStreamableHttpPluginInterface::finished);
    client.send(jsonRequest(u"tools/list"_s, 2));
    QTRY_COMPARE(finishedSpy.count(), 1);
    QCOMPARE(errorSpy.count(), 1);

    // Client can be restarted
    QSignalSpy startedSpy(&client, &McpClientStreamableHttpPluginInterface::started);
    client.start();
    QCOMPARE(startedSpy.count(), 1);
}

void McpClientStreamableHttpTest::shouldSendAuthToken_data()
{
    QTest::addColumn<QStringList>("headers");
    QTest::addColumn<QByteArray>("authToken");
    QTest::addColumn<QByteArray>("authorization");
    QTest::newRow("none") << QStringList() << QByteArray() << QByteArray();
    QTest::newRow("header") << QStringList{u"Authorization: Bearer token"_s} << QByteArray() << "Bearer token"_ba;
    QTest::newRow("auth-token") << QStringList() << "secret"_ba << "Bearer secret"_ba;
    // Auth token replaces Authorization header defined by user
    QTest::newRow("both") << QStringList{u"Authorization: Bearer token"_s} << "secret"_ba << "Bearer secret"_ba;
}

void McpClientStreamableHttpTest::shouldSendAuthToken()
{
    QFETCH(QStringList, headers);
    QFETCH(QByteArray, authToken);
    QFETCH(QByteArray, authorization);
    FakeMcpHttpServer server;
    server.setHandler([](const FakeMcpHttpServer::Request &request, QTcpSocket *socket) {
        handleDefault(request, socket);
    });
    McpClientStreamableHttpPluginInterface client;
    TextAutoGenerateTextMcpProtocolCore::McpProtocolSettings settings;
    settings.setServerUrl(server.url(u"/mcp"_s));
    settings.setHeaders(headers);
    settings.setAuthToken(authToken);
    client.setSettings(settings);
    QSignalSpy receivedSpy(&client, &McpClientStreamableHttpPluginInterface::received);
    client.start();
    client.send(jsonRequest(u"initialize"_s, 1));
    QTRY_COMPARE(receivedSpy.count(), 1);
    client.send(QJsonObject{{"jsonrpc"_L1, u"2.0"_s}, {"method"_L1, u"notifications/initialized"_s}});
    QTRY_COMPARE(server.requests("POST").count(), 2);
    QTRY_VERIFY(!server.requests("GET").isEmpty());
    client.stop();
    QTRY_COMPARE(server.requests("DELETE").count(), 1);

    // POST, GET (event stream) and DELETE
    const auto requests = server.requests();
    for (const auto &request : requests) {
        QCOMPARE(request.header("Authorization"), authorization);
    }
}

void McpClientStreamableHttpTest::shouldDeleteSessionWhenStopped()
{
    FakeMcpHttpServer server;
    server.setHandler([](const FakeMcpHttpServer::Request &request, QTcpSocket *socket) {
        handleDefault(request, socket);
    });
    McpClientStreamableHttpPluginInterface client;
    initialize(client, server);
    QSignalSpy finishedSpy(&client, &McpClientStreamableHttpPluginInterface::finished);
    client.stop();
    QCOMPARE(finishedSpy.count(), 1);
    QTRY_COMPARE(server.requests("DELETE").count(), 1);
    QCOMPARE(server.requests("DELETE").at(0).header("Mcp-Session-Id"), sessionId);
    QCOMPARE(server.requests("DELETE").at(0).header("Authorization"), "Bearer token"_ba);
    // Already stopped
    client.stop();
    QCOMPARE(finishedSpy.count(), 1);
}

void McpClientStreamableHttpTest::shouldReconnectEventStream()
{
    FakeMcpHttpServer server;
    server.setHandler([](const FakeMcpHttpServer::Request &request, QTcpSocket *socket) {
        if (request.method == "GET") {
            if (request.header("Last-Event-ID").isEmpty()) {
                const QJsonObject notification{{"jsonrpc"_L1, u"2.0"_s}, {"method"_L1, u"notifications/tools/list_changed"_s}};
                FakeMcpHttpServer::sendEventStream(socket, "retry: 10\n" + FakeMcpHttpServer::jsonEvent(notification, "get-1"));
            } else {
                // Stop reconnection
                FakeMcpHttpServer::sendResponse(socket, 405);
            }
            return;
        }
        handleDefault(request, socket);
    });
    McpClientStreamableHttpPluginInterface client;
    QSignalSpy receivedSpy(&client, &McpClientStreamableHttpPluginInterface::received);
    initialize(client, server);
    // Event stream is opened after initialize
    QTRY_COMPARE(server.requests("GET").count(), 2);
    QTRY_COMPARE(receivedSpy.count(), 2);
    QCOMPARE(receivedSpy.at(1).at(0).toJsonObject().value("method"_L1).toString(), u"notifications/tools/list_changed"_s);
    const auto gets = server.requests("GET");
    QCOMPARE(gets.at(0).header("Accept"), "text/event-stream"_ba);
    QCOMPARE(gets.at(0).header("Mcp-Session-Id"), sessionId);
    QCOMPARE(gets.at(1).header("Last-Event-ID"), "get-1"_ba);
    // 405: no more reconnection
    QTest::qWait(100);
    QCOMPARE(server.requests("GET").count(), 2);
}

void McpClientStreamableHttpTest::shouldSendStatelessHeaders()
{
    FakeMcpHttpServer server;
    server.setHandler([](const FakeMcpHttpServer::Request &request, QTcpSocket *socket) {
        if (handleDefault(request, socket)) {
            return;
        }
        FakeMcpHttpServer::sendResponse(socket, 200, "application/json", QJsonDocument(result(request.json().value("id"_L1))).toJson(QJsonDocument::Compact));
    });
    McpClientStreamableHttpPluginInterface client;
    TextAutoGenerateTextMcpProtocolCore::McpProtocolSettings settings;
    settings.setServerUrl(server.url(u"/mcp"_s));
    client.setSettings(settings);
    QSignalSpy receivedSpy(&client, &McpClientStreamableHttpPluginInterface::received);
    client.start();
    client.send(statelessRequest(u"server/discover"_s, 1));
    QTRY_COMPARE(receivedSpy.count(), 1);
    // Legacy session, then stateless requests must not use it
    client.send(jsonRequest(u"initialize"_s, 2));
    QTRY_COMPARE(receivedSpy.count(), 2);
    client.send(statelessRequest(u"tools/call"_s, 3, QJsonObject{{"name"_L1, u"météo"_s}}));
    client.send(statelessRequest(u"resources/read"_s, 4, QJsonObject{{"uri"_L1, u"file:///a.txt"_s}}));
    client.send(jsonRequest(u"tools/list"_s, 5));
    QTRY_COMPARE(receivedSpy.count(), 5);

    const auto posts = server.requests("POST");
    QCOMPARE(posts.count(), 5);
    const auto postFor = [&posts](const QString &method) {
        return *std::find_if(posts.cbegin(), posts.cend(), [&method](const FakeMcpHttpServer::Request &request) {
            return request.json().value("method"_L1).toString() == method;
        });
    };
    const auto discover = postFor(u"server/discover"_s);
    QCOMPARE(discover.header("MCP-Protocol-Version"), "2026-07-28"_ba);
    QCOMPARE(discover.header("Mcp-Method"), "server/discover"_ba);
    QVERIFY(!discover.headers.contains("mcp-name"));
    QVERIFY(!discover.headers.contains("mcp-session-id"));

    const auto callTool = postFor(u"tools/call"_s);
    QCOMPARE(callTool.header("MCP-Protocol-Version"), "2026-07-28"_ba);
    QCOMPARE(callTool.header("Mcp-Method"), "tools/call"_ba);
    QCOMPARE(callTool.header("Mcp-Name"), "=?base64?bcOpdMOpbw==?="_ba);
    QVERIFY(!callTool.headers.contains("mcp-session-id"));

    const auto readResource = postFor(u"resources/read"_s);
    QCOMPARE(readResource.header("Mcp-Name"), "file:///a.txt"_ba);
    QVERIFY(!readResource.headers.contains("mcp-session-id"));

    // Legacy request keeps session and negotiated version, without Mcp-* routing headers
    const auto listTools = postFor(u"tools/list"_s);
    QCOMPARE(listTools.header("Mcp-Session-Id"), sessionId);
    QCOMPARE(listTools.header("MCP-Protocol-Version"), "2025-11-25"_ba);
    QVERIFY(!listTools.headers.contains("mcp-method"));
}

void McpClientStreamableHttpTest::shouldNotResumeStatelessStream()
{
    FakeMcpHttpServer server;
    server.setHandler([](const FakeMcpHttpServer::Request &request, QTcpSocket *socket) {
        if (handleDefault(request, socket)) {
            return;
        }
        // Stream closed before response, with an event id
        const QJsonObject progress{{"jsonrpc"_L1, u"2.0"_s}, {"method"_L1, u"notifications/progress"_s}};
        FakeMcpHttpServer::sendEventStream(socket, FakeMcpHttpServer::jsonEvent(progress, "event-1"));
    });
    McpClientStreamableHttpPluginInterface client;
    TextAutoGenerateTextMcpProtocolCore::McpProtocolSettings settings;
    settings.setServerUrl(server.url(u"/mcp"_s));
    client.setSettings(settings);
    QSignalSpy receivedSpy(&client, &McpClientStreamableHttpPluginInterface::received);
    client.start();
    client.send(statelessRequest(u"tools/list"_s, 1));
    QTRY_COMPARE(receivedSpy.count(), 2);
    QCOMPARE(receivedSpy.at(0).at(0).toJsonObject().value("method"_L1).toString(), u"notifications/progress"_s);
    QCOMPARE(receivedSpy.at(1).at(0).toJsonObject().value("error"_L1).toObject().value("code"_L1).toInt(), -32000);
    // Protocol 2026-07-28 doesn't support resumption with Last-Event-ID
    QVERIFY(server.requests("GET").isEmpty());
}

void McpClientStreamableHttpTest::shouldNotExpireSessionWhenStatelessMethodIsNotFound()
{
    FakeMcpHttpServer server;
    server.setHandler([](const FakeMcpHttpServer::Request &request, QTcpSocket *socket) {
        if (handleDefault(request, socket)) {
            return;
        }
        const QJsonObject error{{"jsonrpc"_L1, u"2.0"_s},
                                {"id"_L1, request.json().value("id"_L1)},
                                {"error"_L1, QJsonObject{{"code"_L1, -32601}, {"message"_L1, u"Method not found"_s}}}};
        FakeMcpHttpServer::sendResponse(socket, 404, "application/json", QJsonDocument(error).toJson(QJsonDocument::Compact));
    });
    McpClientStreamableHttpPluginInterface client;
    initialize(client, server);
    QSignalSpy receivedSpy(&client, &McpClientStreamableHttpPluginInterface::received);
    QSignalSpy finishedSpy(&client, &McpClientStreamableHttpPluginInterface::finished);
    client.send(statelessRequest(u"server/discover"_s, 2));
    QTRY_VERIFY(receivedSpy.count() >= 1);
    const QJsonObject response = receivedSpy.at(0).at(0).toJsonObject();
    QCOMPARE(response.value("id"_L1).toInt(), 2);
    QCOMPARE(response.value("error"_L1).toObject().value("code"_L1).toInt(), -32601);
    QCOMPARE(finishedSpy.count(), 0);
}

#include "moc_mcpclientstreamablehttptest.cpp"
