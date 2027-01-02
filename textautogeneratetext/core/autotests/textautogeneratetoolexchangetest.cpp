/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "textautogeneratetoolexchangetest.h"
#include "core/textautogeneratetoolexchange.h"
#include <QJsonObject>
#include <QTest>
QTEST_GUILESS_MAIN(TextAutoGenerateToolExchangeTest)
using namespace Qt::Literals::StringLiterals;
using TextAutoGenerateText::TextAutoGenerateToolExchange;

namespace
{
TextAutoGenerateText::TextAutoGenerateReply::ToolCallArgumentInfo toolCall(const QByteArray &id, const QByteArray &name, const QJsonObject &arguments)
{
    TextAutoGenerateText::TextAutoGenerateReply::ToolCallArgumentInfo call;
    call.id = id;
    call.toolName = name;
    call.arguments = arguments;
    return call;
}
}

TextAutoGenerateToolExchangeTest::TextAutoGenerateToolExchangeTest(QObject *parent)
    : QObject{parent}
{
}

void TextAutoGenerateToolExchangeTest::shouldHaveDefaultValues()
{
    const TextAutoGenerateToolExchange exchange;
    QVERIFY(exchange.isEmpty());
    QVERIFY(exchange.toolExchange().isEmpty());
    QVERIFY(exchange.toolExchangeInfo().isEmpty());

    const TextAutoGenerateToolExchange::ToolExchangeInfo info;
    QVERIFY(info.id.isEmpty());
    QVERIFY(info.name.isEmpty());
    QVERIFY(info.arguments.isEmpty());
    QVERIFY(info.resultPreview.isEmpty());
    QCOMPARE(info.resultSize, -1);
    QVERIFY(!info.hasResult());
}

void TextAutoGenerateToolExchangeTest::shouldAppendToolExchange()
{
    TextAutoGenerateToolExchange exchange;
    exchange.appendToolExchange(u"Let me check"_s,
                                {toolCall("call_1"_ba, "weather"_ba, QJsonObject{{"city"_L1, u"Paris"_s}}), toolCall("call_2"_ba, "time"_ba, {})},
                                {{"call_1"_ba, u"Sunny"_s}, {"call_2"_ba, u"10:00"_s}});
    QVERIFY(!exchange.isEmpty());
    QCOMPARE(exchange.toolExchange().count(), 3);

    const auto infos = exchange.toolExchangeInfo();
    QCOMPARE(infos.count(), 2);
    QCOMPARE(infos.at(0).id, u"call_1"_s);
    QCOMPARE(infos.at(0).name, u"weather"_s);
    QCOMPARE(infos.at(0).arguments, uR"({"city":"Paris"})"_s);
    QCOMPARE(infos.at(0).resultPreview, u"Sunny"_s);
    QCOMPARE(infos.at(0).resultSize, 5);
    QVERIFY(infos.at(0).hasResult());
    QCOMPARE(infos.at(1).name, u"time"_s);
    QCOMPARE(infos.at(1).arguments, u"{}"_s);
    QCOMPARE(infos.at(1).resultPreview, u"10:00"_s);
}

void TextAutoGenerateToolExchangeTest::shouldTruncatePreview()
{
    const QString bigResult = u"line1\nline2 "_s + QString(1000, u'x');
    TextAutoGenerateToolExchange exchange;
    exchange.appendToolExchange({}, {toolCall("call_1"_ba, "read"_ba, {})}, {{"call_1"_ba, bigResult}});
    const auto info = exchange.toolExchangeInfo().constFirst();
    QCOMPARE(info.resultSize, bigResult.size());
    QVERIFY(info.resultPreview.startsWith(u"line1 line2 x"_s));
    QVERIFY(info.resultPreview.endsWith(u'…'));
    QVERIFY(info.resultPreview.size() <= TextAutoGenerateToolExchange::previewMaxLength + 1);
}

void TextAutoGenerateToolExchangeTest::shouldRebuildInfoFromJson()
{
    TextAutoGenerateToolExchange exchange;
    exchange.appendToolExchange(u"Let me check"_s, {toolCall("call_1"_ba, "weather"_ba, QJsonObject{{"days"_L1, 2}})}, {{"call_1"_ba, u"Sunny"_s}});
    // A tool call without result yet
    exchange.appendToolExchange({}, {toolCall("call_2"_ba, "time"_ba, {})}, {});

    TextAutoGenerateToolExchange loaded;
    loaded.setToolExchange(exchange.toolExchange());
    QCOMPARE(loaded.toolExchange(), exchange.toolExchange());
    QCOMPARE(loaded.toolExchangeInfo(), exchange.toolExchangeInfo());
    QCOMPARE(loaded.toolExchangeInfo().count(), 2);
    QVERIFY(!loaded.toolExchangeInfo().at(1).hasResult());

    loaded.setToolExchange({});
    QVERIFY(loaded.isEmpty());
    QVERIFY(loaded.toolExchangeInfo().isEmpty());
}

void TextAutoGenerateToolExchangeTest::shouldMatchResultByNameWithoutId()
{
    // Ollama doesn't generate tool call id
    TextAutoGenerateToolExchange exchange;
    exchange.appendToolExchange({}, {toolCall({}, "weather"_ba, {}), toolCall({}, "time"_ba, {})}, {{{}, u"Sunny"_s}, {{}, u"10:00"_s}});
    const auto infos = exchange.toolExchangeInfo();
    QCOMPARE(infos.count(), 2);
    QCOMPARE(infos.at(0).resultPreview, u"Sunny"_s);
    QCOMPARE(infos.at(1).resultPreview, u"10:00"_s);
}

void TextAutoGenerateToolExchangeTest::shouldCompareOnlyExchange()
{
    TextAutoGenerateToolExchange first;
    TextAutoGenerateToolExchange second;
    QVERIFY(first == second);
    first.appendToolExchange({}, {toolCall("call_1"_ba, "weather"_ba, {})}, {{"call_1"_ba, u"Sunny"_s}});
    QVERIFY(!(first == second));
    second.setToolExchange(first.toolExchange());
    QVERIFY(first == second);
}

void TextAutoGenerateToolExchangeTest::shouldReturnFullDetails()
{
    QVERIFY(TextAutoGenerateToolExchange().fullDetails().isEmpty());

    const TextAutoGenerateToolExchange::ToolExchangeDetails defaultDetails;
    QVERIFY(defaultDetails.id.isEmpty());
    QVERIFY(defaultDetails.name.isEmpty());
    QVERIFY(defaultDetails.arguments.isEmpty());
    QVERIFY(defaultDetails.result.isEmpty());
    QVERIFY(!defaultDetails.hasResult);

    const QString bigResult = u"line1\nline2 "_s + QString(1000, u'x');
    TextAutoGenerateToolExchange exchange;
    exchange.appendToolExchange(u"Let me check"_s,
                                {toolCall("call_1"_ba, "read"_ba, QJsonObject{{"path"_L1, u"/tmp/foo"_s}}), toolCall("call_2"_ba, "time"_ba, {})},
                                {{"call_2"_ba, u"10:00"_s}, {"call_1"_ba, bigResult}});
    // A tool call without result yet
    exchange.appendToolExchange({}, {toolCall("call_3"_ba, "weather"_ba, {})}, {});

    const auto detailsList = exchange.fullDetails();
    QCOMPARE(detailsList.count(), 3);
    QCOMPARE(detailsList.at(0).id, u"call_1"_s);
    QCOMPARE(detailsList.at(0).name, u"read"_s);
    QCOMPARE(detailsList.at(0).arguments, u"{\n    \"path\": \"/tmp/foo\"\n}"_s);
    // Result is not truncated
    QCOMPARE(detailsList.at(0).result, bigResult);
    QVERIFY(detailsList.at(0).hasResult);
    QCOMPARE(detailsList.at(1).name, u"time"_s);
    QCOMPARE(detailsList.at(1).arguments, u"{\n}"_s);
    QCOMPARE(detailsList.at(1).result, u"10:00"_s);
    QVERIFY(detailsList.at(1).hasResult);
    QCOMPARE(detailsList.at(2).name, u"weather"_s);
    QVERIFY(!detailsList.at(2).hasResult);
    QVERIFY(detailsList.at(2).result.isEmpty());

    // Same as summary
    QCOMPARE(detailsList.count(), exchange.toolExchangeInfo().count());
}

void TextAutoGenerateToolExchangeTest::shouldReturnFullDetailsWithoutId()
{
    // Ollama doesn't generate tool call id: same tool called twice
    TextAutoGenerateToolExchange exchange;
    exchange.appendToolExchange(
        {},
        {toolCall({}, "weather"_ba, QJsonObject{{"city"_L1, u"Paris"_s}}), toolCall({}, "weather"_ba, QJsonObject{{"city"_L1, u"Rome"_s}})},
        {{{}, u"Sunny"_s}, {{}, u"Rainy"_s}});
    const auto detailsList = exchange.fullDetails();
    QCOMPARE(detailsList.count(), 2);
    QVERIFY(detailsList.at(0).arguments.contains(u"Paris"_s));
    QCOMPARE(detailsList.at(0).result, u"Sunny"_s);
    QVERIFY(detailsList.at(1).arguments.contains(u"Rome"_s));
    QCOMPARE(detailsList.at(1).result, u"Rainy"_s);
}

#include "moc_textautogeneratetoolexchangetest.cpp"
