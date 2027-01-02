/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "mcpprotocolrequestmetatest.h"
#include "impl/mcpprotocolrequestmeta.h"
#include <QJsonObject>
#include <QTest>
using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;
QTEST_GUILESS_MAIN(McpProtocolRequestMetaTest)

McpProtocolRequestMetaTest::McpProtocolRequestMetaTest(QObject *parent)
    : QObject{parent}
{
}

void McpProtocolRequestMetaTest::shouldHaveDefaultValues()
{
    const McpProtocolRequestMeta w;
    QVERIFY(!w.progressToken().has_value());
    QVERIFY(!w.protocolVersion().has_value());
    QVERIFY(!w.clientCapabilities().has_value());
    QVERIFY(!w.clientInfo().has_value());
    QVERIFY(!w.logLevel().has_value());
    QVERIFY(w.additionalProperties().isEmpty());
    QVERIFY(McpProtocolRequestMeta::toJson(w).isEmpty());
}

void McpProtocolRequestMetaTest::shouldLoadAndSaveMeta()
{
    const QJsonObject obj{{"progressToken"_L1, u"token-1"_s}, {"io.modelcontextprotocol/related-task"_L1, QJsonObject{{"taskId"_L1, u"t1"_s}}}};
    const McpProtocolRequestMeta meta = McpProtocolRequestMeta::fromJson(obj);
    QCOMPARE(meta.progressToken(), McpProtocolUtils::ProgressToken(u"token-1"_s));
    QCOMPARE(meta.additionalProperties().count(), 1);
    QVERIFY(!meta.additionalProperties().contains("progressToken"_L1));
    QCOMPARE(McpProtocolRequestMeta::toJson(meta), obj);
    QCOMPARE(McpProtocolRequestMeta::fromJson(McpProtocolRequestMeta::toJson(meta)), meta);

    const McpProtocolRequestMeta numberToken = McpProtocolRequestMeta::fromJson(QJsonObject{{"progressToken"_L1, 4}});
    QCOMPARE(numberToken.progressToken(), McpProtocolUtils::ProgressToken(qint64(4)));
}

void McpProtocolRequestMetaTest::shouldKeepInvalidProgressToken()
{
    // Invalid token is not converted to an empty token: it's saved again as is
    const QJsonObject obj{{"progressToken"_L1, QJsonValue::Null}};
    const McpProtocolRequestMeta meta = McpProtocolRequestMeta::fromJson(obj);
    QVERIFY(!meta.progressToken().has_value());
    QCOMPARE(McpProtocolRequestMeta::toJson(meta), obj);
}

void McpProtocolRequestMetaTest::shouldLoadAndSaveStatelessMeta()
{
    const QJsonObject capabilities{{"elicitation"_L1, QJsonObject{{"form"_L1, QJsonObject{}}}}};
    const QJsonObject clientInfo{{"name"_L1, u"kmail"_s}, {"version"_L1, u"6.0"_s}};
    const QJsonObject obj{{"io.modelcontextprotocol/protocolVersion"_L1, u"2026-07-28"_s},
                          {"io.modelcontextprotocol/clientCapabilities"_L1, capabilities},
                          {"io.modelcontextprotocol/clientInfo"_L1, clientInfo},
                          {"io.modelcontextprotocol/logLevel"_L1, u"warning"_s},
                          {"traceparent"_L1, u"00-abc-def-01"_s}};
    const McpProtocolRequestMeta meta = McpProtocolRequestMeta::fromJson(obj);
    QCOMPARE(meta.protocolVersion(), u"2026-07-28"_s);
    QVERIFY(meta.clientCapabilities().has_value());
    QVERIFY(meta.clientCapabilities()->elicitation().has_value());
    QVERIFY(meta.clientInfo().has_value());
    QCOMPARE(meta.clientInfo()->name(), u"kmail"_s);
    QCOMPARE(meta.clientInfo()->version(), u"6.0"_s);
    QCOMPARE(meta.logLevel(), McpProtocolUtils::LoggingLevel::Warning);
    // Only unknown keys stay in additionalProperties
    QCOMPARE(meta.additionalProperties().keys(), QStringList{u"traceparent"_s});
    QCOMPARE(McpProtocolRequestMeta::toJson(meta), obj);
    QCOMPARE(McpProtocolRequestMeta::fromJson(McpProtocolRequestMeta::toJson(meta)), meta);
}

void McpProtocolRequestMetaTest::shouldKeepInvalidStatelessMeta()
{
    // Invalid values are not converted: they're saved again as is
    const QJsonObject obj{{"io.modelcontextprotocol/protocolVersion"_L1, 12},
                          {"io.modelcontextprotocol/clientCapabilities"_L1, u"foo"_s},
                          {"io.modelcontextprotocol/clientInfo"_L1, true},
                          {"io.modelcontextprotocol/logLevel"_L1, u"verbose"_s}};
    const McpProtocolRequestMeta meta = McpProtocolRequestMeta::fromJson(obj);
    QVERIFY(!meta.protocolVersion().has_value());
    QVERIFY(!meta.clientCapabilities().has_value());
    QVERIFY(!meta.clientInfo().has_value());
    QVERIFY(!meta.logLevel().has_value());
    QCOMPARE(meta.additionalProperties().count(), 4);
    QCOMPARE(McpProtocolRequestMeta::toJson(meta), obj);
}

#include "moc_mcpprotocolrequestmetatest.cpp"
