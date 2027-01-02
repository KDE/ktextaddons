/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "mcpprotocolhttputilstest.h"
#include "common/mcpprotocolhttputils.h"
#include <QJsonObject>
#include <QTest>
using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;
QTEST_GUILESS_MAIN(McpProtocolHttpUtilsTest)

McpProtocolHttpUtilsTest::McpProtocolHttpUtilsTest(QObject *parent)
    : QObject{parent}
{
}

void McpProtocolHttpUtilsTest::shouldReturnMessageProtocolVersion()
{
    const QJsonObject message{
        {"method"_L1, u"tools/list"_s},
        {"params"_L1, QJsonObject{{"_meta"_L1, QJsonObject{{"io.modelcontextprotocol/protocolVersion"_L1, u"2026-07-28"_s}}}}},
    };
    QCOMPARE(McpProtocolHttpUtils::messageProtocolVersion(message), u"2026-07-28"_s);
    QVERIFY(McpProtocolHttpUtils::messageProtocolVersion(QJsonObject{{"method"_L1, u"tools/list"_s}}).isEmpty());
}

void McpProtocolHttpUtilsTest::shouldDetectStatelessProtocolVersion()
{
    QVERIFY(McpProtocolHttpUtils::isStatelessProtocolVersion(u"2026-07-28"_s));
    QVERIFY(!McpProtocolHttpUtils::isStatelessProtocolVersion(u"2025-11-25"_s));
    QVERIFY(!McpProtocolHttpUtils::isStatelessProtocolVersion(u"2024-11-05"_s));
    QVERIFY(!McpProtocolHttpUtils::isStatelessProtocolVersion({}));
    QVERIFY(!McpProtocolHttpUtils::isStatelessProtocolVersion(u"foo"_s));
}

void McpProtocolHttpUtilsTest::shouldReturnNameHeaderValue()
{
    QCOMPARE(McpProtocolHttpUtils::nameHeaderValue(QJsonObject{{"method"_L1, u"tools/call"_s}, {"params"_L1, QJsonObject{{"name"_L1, u"weather"_s}}}}),
             u"weather"_s);
    QCOMPARE(McpProtocolHttpUtils::nameHeaderValue(QJsonObject{{"method"_L1, u"prompts/get"_s}, {"params"_L1, QJsonObject{{"name"_L1, u"review"_s}}}}),
             u"review"_s);
    QCOMPARE(McpProtocolHttpUtils::nameHeaderValue(
                 QJsonObject{{"method"_L1, u"resources/read"_s}, {"params"_L1, QJsonObject{{"uri"_L1, u"file:///a.txt"_s}, {"name"_L1, u"x"_s}}}}),
             u"file:///a.txt"_s);
    QVERIFY(McpProtocolHttpUtils::nameHeaderValue(QJsonObject{{"method"_L1, u"tools/list"_s}, {"params"_L1, QJsonObject{{"name"_L1, u"x"_s}}}}).isEmpty());
    // Tasks extension: task id
    for (const QString &method : {u"tasks/get"_s, u"tasks/update"_s, u"tasks/cancel"_s}) {
        QVERIFY(McpProtocolHttpUtils::requiresNameHeader(method));
        QCOMPARE(McpProtocolHttpUtils::nameHeaderValue(QJsonObject{{"method"_L1, method}, {"params"_L1, QJsonObject{{"taskId"_L1, u"task-1"_s}}}}),
                 u"task-1"_s);
    }
    QVERIFY(!McpProtocolHttpUtils::requiresNameHeader(u"tasks/list"_s));
}

void McpProtocolHttpUtilsTest::shouldEncodeHeaderValue_data()
{
    QTest::addColumn<QString>("value");
    QTest::addColumn<QByteArray>("encoded");
    QTest::newRow("ascii") << u"get_weather"_s << "get_weather"_ba;
    QTest::newRow("uri") << u"file:///projects/myapp/config.json"_s << "file:///projects/myapp/config.json"_ba;
    QTest::newRow("empty") << QString() << QByteArray();
    QTest::newRow("utf8") << u"Hello, 世界"_s << "=?base64?SGVsbG8sIOS4lueVjA==?="_ba;
    QTest::newRow("sentinel") << u"=?base64?abc?="_s << "=?base64?PT9iYXNlNjQ/YWJjPz0=?="_ba;
    QTest::newRow("control") << u"a\nb"_s << "=?base64?YQpi?="_ba;
    QTest::newRow("leading-space") << u" a"_s << "=?base64?IGE=?="_ba;
}

void McpProtocolHttpUtilsTest::shouldEncodeHeaderValue()
{
    QFETCH(QString, value);
    QFETCH(QByteArray, encoded);
    QCOMPARE(McpProtocolHttpUtils::encodeHeaderValue(value), encoded);
    QCOMPARE(McpProtocolHttpUtils::decodeHeaderValue(encoded), std::optional<QString>(value));
}

void McpProtocolHttpUtilsTest::shouldRejectInvalidHeaderValue()
{
    QCOMPARE(McpProtocolHttpUtils::decodeHeaderValue("=?base64?!!!?="_ba), std::nullopt);
    QCOMPARE(McpProtocolHttpUtils::decodeHeaderValue("caf\xc3\xa9"_ba), std::nullopt);
}

#include "moc_mcpprotocolhttputilstest.cpp"
