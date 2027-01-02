/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "mcpserverstdiotest.h"
#include "stdio/mcpclientstdioplugininterface.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QSignalSpy>
#include <QTest>
using namespace Qt::Literals::StringLiterals;
QTEST_GUILESS_MAIN(McpServerStdioTest)

namespace
{
QJsonObject jsonRequest(const QString &method, int id, const QJsonObject &params = {})
{
    QJsonObject obj{{"jsonrpc"_L1, u"2.0"_s}, {"id"_L1, id}, {"method"_L1, method}};
    if (!params.isEmpty()) {
        obj["params"_L1] = params;
    }
    return obj;
}

QJsonObject initializeRequest(int id, const QString &protocolVersion = u"2025-11-25"_s)
{
    return jsonRequest(u"initialize"_s,
                       id,
                       QJsonObject{{"protocolVersion"_L1, protocolVersion},
                                   {"capabilities"_L1, QJsonObject{}},
                                   {"clientInfo"_L1, QJsonObject{{"name"_L1, u"test"_s}, {"version"_L1, u"1"_s}}}});
}

// Stateless request (protocol 2026-07-28): version and client capabilities are in "_meta"
QJsonObject statelessRequest(const QString &method, int id, const QString &protocolVersion = u"2026-07-28"_s, QJsonObject params = {}, bool capabilities = true)
{
    QJsonObject meta{{"io.modelcontextprotocol/protocolVersion"_L1, protocolVersion}};
    if (capabilities) {
        meta["io.modelcontextprotocol/clientCapabilities"_L1] = QJsonObject{};
    }
    params["_meta"_L1] = meta;
    return jsonRequest(method, id, params);
}

int errorCode(const QJsonObject &response)
{
    return response.value("error"_L1).toObject().value("code"_L1).toInt();
}

QByteArray line(const QJsonObject &obj)
{
    return QJsonDocument(obj).toJson(QJsonDocument::Compact) + '\n';
}

QString helperPath()
{
    return QStringLiteral(MCPSERVERSTDIOHELPER_PATH);
}

// Read one line of stdout, it must be a json object
QJsonObject readMessage(QProcess &process)
{
    while (!process.canReadLine()) {
        if (!process.waitForReadyRead(5000)) {
            return {};
        }
    }
    const QByteArray data = process.readLine();
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(data, &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        qWarning() << "Invalid line in stdout:" << data;
        return {};
    }
    return doc.object();
}

void startHelper(QProcess &process)
{
    // Logs must go to stderr: stdout contains only messages
    process.setProcessChannelMode(QProcess::SeparateChannels);
    process.start(helperPath(), QStringList());
    QVERIFY(process.waitForStarted());
}
}

McpServerStdioTest::McpServerStdioTest(QObject *parent)
    : QObject{parent}
{
}

void McpServerStdioTest::shouldExchangeMessagesWithClient()
{
    McpClientStdioPluginInterface client;
    TextAutoGenerateTextMcpProtocolCore::McpProtocolSettings settings;
    settings.setCommand(helperPath());
    client.setSettings(settings);
    QSignalSpy startedSpy(&client, &McpClientStdioPluginInterface::started);
    QSignalSpy receivedSpy(&client, &McpClientStdioPluginInterface::received);
    QSignalSpy finishedSpy(&client, &McpClientStdioPluginInterface::finished);
    client.start();
    QTRY_COMPARE(startedSpy.count(), 1);

    client.send(initializeRequest(1));
    QTRY_COMPARE(receivedSpy.count(), 1);
    const QJsonObject initializeResponse = receivedSpy.at(0).at(0).toJsonObject();
    QCOMPARE(initializeResponse.value("id"_L1).toInt(), 1);
    const QJsonObject result = initializeResponse.value("result"_L1).toObject();
    QCOMPARE(result.value("protocolVersion"_L1).toString(), u"2025-11-25"_s);
    QCOMPARE(result.value("serverInfo"_L1).toObject().value("name"_L1).toString(), u"mcpserverstdiohelper"_s);

    client.send(QJsonObject{{"jsonrpc"_L1, u"2.0"_s}, {"method"_L1, u"notifications/initialized"_s}});
    client.send(jsonRequest(u"ping"_s, 2));
    QTRY_COMPARE(receivedSpy.count(), 2);
    QCOMPARE(receivedSpy.at(1).at(0).toJsonObject().value("id"_L1).toInt(), 2);
    QVERIFY(receivedSpy.at(1).at(0).toJsonObject().contains("result"_L1));

    client.send(jsonRequest(u"tools/list"_s, 3));
    QTRY_COMPARE(receivedSpy.count(), 3);
    QVERIFY(receivedSpy.at(2).at(0).toJsonObject().value("result"_L1).toObject().value("tools"_L1).isArray());

    client.send(jsonRequest(u"does/not/exist"_s, 4));
    QTRY_COMPARE(receivedSpy.count(), 4);
    QCOMPARE(receivedSpy.at(3).at(0).toJsonObject().value("error"_L1).toObject().value("code"_L1).toInt(), -32601);

    client.stop();
    QTRY_COMPARE(finishedSpy.count(), 1);
}

void McpServerStdioTest::shouldNegotiateProtocolVersion()
{
    McpClientStdioPluginInterface client;
    TextAutoGenerateTextMcpProtocolCore::McpProtocolSettings settings;
    settings.setCommand(helperPath());
    client.setSettings(settings);
    QSignalSpy startedSpy(&client, &McpClientStdioPluginInterface::started);
    QSignalSpy receivedSpy(&client, &McpClientStdioPluginInterface::received);
    client.start();
    QTRY_COMPARE(startedSpy.count(), 1);

    // Supported version requested by client is kept
    client.send(initializeRequest(1, u"2025-06-18"_s));
    QTRY_COMPARE(receivedSpy.count(), 1);
    QCOMPARE(receivedSpy.at(0).at(0).toJsonObject().value("result"_L1).toObject().value("protocolVersion"_L1).toString(), u"2025-06-18"_s);

    // 2026-07-28 removed initialize: server must answer with the latest version using initialize
    client.send(initializeRequest(2, u"2026-07-28"_s));
    QTRY_COMPARE(receivedSpy.count(), 2);
    QCOMPARE(receivedSpy.at(1).at(0).toJsonObject().value("result"_L1).toObject().value("protocolVersion"_L1).toString(), u"2025-11-25"_s);

    // Unknown version
    client.send(initializeRequest(3, u"kde"_s));
    QTRY_COMPARE(receivedSpy.count(), 3);
    QCOMPARE(receivedSpy.at(2).at(0).toJsonObject().value("result"_L1).toObject().value("protocolVersion"_L1).toString(), u"2025-11-25"_s);
    client.stop();
}

void McpServerStdioTest::shouldExitWhenStdinIsClosed()
{
    QProcess process;
    startHelper(process);
    process.closeWriteChannel();
    QVERIFY(process.waitForFinished(5000));
    QCOMPARE(process.exitStatus(), QProcess::NormalExit);
    QCOMPARE(process.exitCode(), 0);
    // Nothing written in stdout
    QVERIFY(process.readAllStandardOutput().isEmpty());
}

void McpServerStdioTest::shouldIgnoreInvalidJson()
{
    QProcess process;
    startHelper(process);
    process.write("not json\n\n"_ba + line(initializeRequest(1)));
    const QJsonObject response = readMessage(process);
    QCOMPARE(response.value("id"_L1).toInt(), 1);
    QVERIFY(response.contains("result"_L1));
    process.closeWriteChannel();
    QVERIFY(process.waitForFinished(5000));
    QCOMPARE(process.exitCode(), 0);
}

void McpServerStdioTest::shouldReadMessageSplitInSeveralWrites()
{
    QProcess process;
    startHelper(process);
    const QByteArray data = line(initializeRequest(1)) + line(jsonRequest(u"ping"_s, 2));
    const qsizetype middle = data.size() / 3;
    process.write(data.left(middle));
    QVERIFY(process.waitForBytesWritten());
    QTest::qWait(100);
    process.write(data.mid(middle));
    QCOMPARE(readMessage(process).value("id"_L1).toInt(), 1);
    QCOMPARE(readMessage(process).value("id"_L1).toInt(), 2);
    process.closeWriteChannel();
    QVERIFY(process.waitForFinished(5000));
}

void McpServerStdioTest::shouldHandleStatelessRequests()
{
    QProcess process;
    startHelper(process);
    const QJsonObject readUnknown{{"uri"_L1, u"file:///unknown.txt"_s}};

    // No initialize: stateless requests are answered
    process.write(line(statelessRequest(u"tools/list"_s, 1)));
    QJsonObject response = readMessage(process);
    QCOMPARE(response.value("id"_L1).toInt(), 1);
    QVERIFY(response.value("result"_L1).toObject().value("tools"_L1).isArray());

    // Error code of request version
    process.write(line(statelessRequest(u"resources/read"_s, 2, u"2026-07-28"_s, readUnknown)));
    QCOMPARE(errorCode(readMessage(process)), -32602);

    // Version in "_meta" must be a stateless version
    for (const QString &version : {u"2025-11-25"_s, u"kde"_s}) {
        process.write(line(statelessRequest(u"ping"_s, 3, version)));
        response = readMessage(process);
        QCOMPARE(errorCode(response), -32022);
        const QJsonObject data = response.value("error"_L1).toObject().value("data"_L1).toObject();
        QCOMPARE(data.value("requested"_L1).toString(), version);
        QVERIFY(data.value("supported"_L1).toArray().contains(u"2026-07-28"_s));
    }

    // Client capabilities are required
    process.write(line(statelessRequest(u"ping"_s, 4, u"2026-07-28"_s, {}, false)));
    QCOMPARE(errorCode(readMessage(process)), -32602);

    // Removed methods
    process.write(line(statelessRequest(u"initialize"_s, 5)));
    QCOMPARE(errorCode(readMessage(process)), -32601);
    process.write(line(statelessRequest(u"logging/setLevel"_s, 6, u"2026-07-28"_s, QJsonObject{{"level"_L1, u"debug"_s}})));
    QCOMPARE(errorCode(readMessage(process)), -32601);

    // Stateless requests don't change negotiated version
    process.write(line(initializeRequest(7)));
    QCOMPARE(readMessage(process).value("result"_L1).toObject().value("protocolVersion"_L1).toString(), u"2025-11-25"_s);
    process.write(line(jsonRequest(u"resources/read"_s, 8, readUnknown)));
    QCOMPARE(errorCode(readMessage(process)), -32002);
    process.write(line(statelessRequest(u"resources/read"_s, 9, u"2026-07-28"_s, readUnknown)));
    QCOMPARE(errorCode(readMessage(process)), -32602);
    process.write(line(jsonRequest(u"resources/read"_s, 10, readUnknown)));
    QCOMPARE(errorCode(readMessage(process)), -32002);

    process.closeWriteChannel();
    QVERIFY(process.waitForFinished(5000));
}

#include "moc_mcpserverstdiotest.cpp"
