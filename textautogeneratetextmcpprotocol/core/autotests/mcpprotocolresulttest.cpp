/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "mcpprotocolresulttest.h"
#include "impl/mcpprotocolresult.h"
#include <QJsonObject>
#include <QTest>
using namespace Qt::Literals::StringLiterals;
QTEST_GUILESS_MAIN(McpProtocolResultTest)

McpProtocolResultTest::McpProtocolResultTest(QObject *parent)
    : QObject{parent}
{
}

void McpProtocolResultTest::shouldHaveDefaultValues()
{
    const TextAutoGenerateTextMcpProtocolCore::McpProtocolResult w;
    QVERIFY(!w.meta().has_value());
    QVERIFY(w.additionalProperties().isEmpty());
    QVERIFY(!w.resultType().has_value());
    QVERIFY(!w.serverInfo().has_value());
    QCOMPARE(w.effectiveResultType(), TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::ResultType::Complete);
}

void McpProtocolResultTest::shouldLoadAndSaveMetaAndAdditionalProperties()
{
    QJsonObject meta;
    meta["progressToken"_L1] = u"token"_s;
    meta["foo"_L1] = 12;
    QJsonObject obj;
    obj["_meta"_L1] = meta;
    obj["extra"_L1] = u"value"_s;
    obj["other"_L1] = true;

    const auto result = TextAutoGenerateTextMcpProtocolCore::McpProtocolResult::fromJson(obj);
    QVERIFY(result.meta().has_value());
    QVERIFY(result.meta()->meta().has_value());
    QCOMPARE(result.meta()->meta()->value(u"progressToken"_s), QJsonValue(u"token"_s));
    QCOMPARE(result.additionalProperties().count(), 2);

    const QJsonObject saved = TextAutoGenerateTextMcpProtocolCore::McpProtocolResult::toJson(result);
    QCOMPARE(saved, obj);
    QCOMPARE(saved.value("_meta"_L1).toObject(), meta);
    QCOMPARE(TextAutoGenerateTextMcpProtocolCore::McpProtocolResult::fromJson(saved), result);
}

void McpProtocolResultTest::shouldLoadAndSaveResultType_data()
{
    using TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::ResultType;
    QTest::addColumn<QString>("value");
    QTest::addColumn<ResultType>("type");
    QTest::newRow("complete") << u"complete"_s << ResultType::Complete;
    QTest::newRow("input_required") << u"input_required"_s << ResultType::InputRequired;
}

void McpProtocolResultTest::shouldLoadAndSaveResultType()
{
    using TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::ResultType;
    QFETCH(QString, value);
    QFETCH(ResultType, type);
    QJsonObject obj;
    obj["resultType"_L1] = value;
    obj["content"_L1] = u"foo"_s;

    const auto result = TextAutoGenerateTextMcpProtocolCore::McpProtocolResult::fromJson(obj);
    QCOMPARE(result.resultType(), type);
    QCOMPARE(result.effectiveResultType(), type);
    // resultType is a known key: only "content" stays in additionalProperties
    QCOMPARE(result.additionalProperties().count(), 1);
    QCOMPARE(TextAutoGenerateTextMcpProtocolCore::McpProtocolResult::toJson(result), obj);
}

void McpProtocolResultTest::shouldTreatMissingResultTypeAsComplete()
{
    // Result from a server older than 2026-07-28
    QJsonObject obj;
    obj["content"_L1] = u"foo"_s;
    const auto result = TextAutoGenerateTextMcpProtocolCore::McpProtocolResult::fromJson(obj);
    QVERIFY(!result.resultType().has_value());
    QCOMPARE(result.effectiveResultType(), TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::ResultType::Complete);
    // No resultType written when not set: legacy output is unchanged
    QVERIFY(!TextAutoGenerateTextMcpProtocolCore::McpProtocolResult::toJson(result).contains("resultType"_L1));
}

void McpProtocolResultTest::shouldKeepUnknownResultType()
{
    QJsonObject obj;
    obj["resultType"_L1] = u"future_value"_s;
    const auto result = TextAutoGenerateTextMcpProtocolCore::McpProtocolResult::fromJson(obj);
    QVERIFY(!result.resultType().has_value());
    QCOMPARE(result.additionalProperties().value("resultType"_L1), QJsonValue(u"future_value"_s));
    QCOMPARE(TextAutoGenerateTextMcpProtocolCore::McpProtocolResult::toJson(result), obj);
}

void McpProtocolResultTest::shouldLoadAndSaveServerInfo()
{
    const QJsonObject serverInfo{{"name"_L1, u"server"_s}, {"version"_L1, u"1.0"_s}};
    QJsonObject obj;
    obj["_meta"_L1] = QJsonObject{{"io.modelcontextprotocol/serverInfo"_L1, serverInfo}, {"foo"_L1, 1}};
    auto result = TextAutoGenerateTextMcpProtocolCore::McpProtocolResult::fromJson(obj);
    QVERIFY(result.serverInfo().has_value());
    QCOMPARE(result.serverInfo()->name(), u"server"_s);
    QCOMPARE(TextAutoGenerateTextMcpProtocolCore::McpProtocolResult::toJson(result), obj);

    // Removing serverInfo keeps the other _meta keys
    result.setServerInfo(std::nullopt);
    QVERIFY(!result.serverInfo().has_value());
    QCOMPARE(TextAutoGenerateTextMcpProtocolCore::McpProtocolResult::toJson(result).value("_meta"_L1).toObject(), QJsonObject({{"foo"_L1, 1}}));
}

void McpProtocolResultTest::shouldSetServerInfo()
{
    TextAutoGenerateTextMcpProtocolCore::McpProtocolResult result;
    TextAutoGenerateTextMcpProtocolCore::McpProtocolImplementation info;
    info.setName(u"server"_s);
    info.setVersion(u"2.0"_s);
    result.setServerInfo(info);
    QCOMPARE(result.serverInfo(), info);
    const QJsonObject saved = TextAutoGenerateTextMcpProtocolCore::McpProtocolResult::toJson(result);
    QCOMPARE(saved.value("_meta"_L1).toObject().value("io.modelcontextprotocol/serverInfo"_L1).toObject().value("name"_L1), QJsonValue(u"server"_s));

    // Removing the only _meta key removes _meta
    result.setServerInfo(std::nullopt);
    QVERIFY(!result.meta().has_value());
    QVERIFY(!TextAutoGenerateTextMcpProtocolCore::McpProtocolResult::toJson(result).contains("_meta"_L1));
}

#include "moc_mcpprotocolresulttest.cpp"
