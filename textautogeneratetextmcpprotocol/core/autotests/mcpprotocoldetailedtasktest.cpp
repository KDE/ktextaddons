/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "mcpprotocoldetailedtasktest.h"
#include "impl/mcpprotocoldetailedtask.h"
#include <QJsonArray>
#include <QJsonObject>
#include <QTest>
QTEST_GUILESS_MAIN(McpProtocolDetailedTaskTest)
using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;

namespace
{
QJsonObject task(const QString &status)
{
    return QJsonObject{{"taskId"_L1, u"786512e2-9e0d-44bd-8f29-789f320fe840"_s},
                       {"status"_L1, status},
                       {"createdAt"_L1, u"2025-11-25T10:30:00Z"_s},
                       {"lastUpdatedAt"_L1, u"2025-11-25T10:40:00Z"_s},
                       {"ttlMs"_L1, 60000},
                       {"pollIntervalMs"_L1, 5000}};
}
}

McpProtocolDetailedTaskTest::McpProtocolDetailedTaskTest(QObject *parent)
    : QObject{parent}
{
}

void McpProtocolDetailedTaskTest::shouldHaveDefaultValues()
{
    const McpProtocolDetailedTask w;
    QVERIFY(w.taskId().isEmpty());
    QCOMPARE(w.status(), McpProtocolUtils::TaskStatus::Unknown);
    QVERIFY(!w.statusMessage().has_value());
    QVERIFY(w.createdAt().isEmpty());
    QVERIFY(w.lastUpdatedAt().isEmpty());
    QVERIFY(!w.ttlMs().has_value());
    QVERIFY(!w.pollIntervalMs().has_value());
    QVERIFY(!w.result().has_value());
    QVERIFY(!w.error().has_value());
    QVERIFY(!w.inputRequests().has_value());
    QVERIFY(!w.isValid());
    QVERIFY(!w.isTerminal());
}

void McpProtocolDetailedTaskTest::shouldParseWorkingTask()
{
    QJsonObject obj = task(u"working"_s);
    // Fields of CreateTaskResult
    obj["resultType"_L1] = u"task"_s;
    obj["statusMessage"_L1] = u"Searching…"_s;
    const McpProtocolDetailedTask t = McpProtocolDetailedTask::fromJson(obj);
    QVERIFY(t.isValid());
    QVERIFY(!t.isTerminal());
    QCOMPARE(t.taskId(), u"786512e2-9e0d-44bd-8f29-789f320fe840"_s);
    QCOMPARE(t.status(), McpProtocolUtils::TaskStatus::Working);
    QCOMPARE(t.statusMessage(), u"Searching…"_s);
    QCOMPARE(t.createdAt(), u"2025-11-25T10:30:00Z"_s);
    QCOMPARE(t.lastUpdatedAt(), u"2025-11-25T10:40:00Z"_s);
    QCOMPARE(t.ttlMs(), 60000);
    QCOMPARE(t.pollIntervalMs(), 5000);

    // null ttl: unlimited
    obj["ttlMs"_L1] = QJsonValue::Null;
    QVERIFY(!McpProtocolDetailedTask::fromJson(obj).ttlMs().has_value());
}

void McpProtocolDetailedTaskTest::shouldParseCompletedTask()
{
    QJsonObject obj = task(u"completed"_s);
    const QJsonObject callToolResult{{"content"_L1, QJsonArray{QJsonObject{{"type"_L1, u"text"_s}, {"text"_L1, u"done"_s}}}}, {"isError"_L1, false}};
    obj["result"_L1] = callToolResult;
    const McpProtocolDetailedTask t = McpProtocolDetailedTask::fromJson(obj);
    QVERIFY(t.isTerminal());
    QCOMPARE(t.result(), callToolResult);
    QVERIFY(!t.error().has_value());
}

void McpProtocolDetailedTaskTest::shouldParseFailedTask()
{
    QJsonObject obj = task(u"failed"_s);
    obj["statusMessage"_L1] = u"Tool execution failed: API rate limit exceeded"_s;
    obj["error"_L1] = QJsonObject{{"code"_L1, -32603}, {"message"_L1, u"API rate limit exceeded"_s}};
    const McpProtocolDetailedTask t = McpProtocolDetailedTask::fromJson(obj);
    QVERIFY(t.isTerminal());
    QVERIFY(t.error().has_value());
    QCOMPARE(t.error()->code(), -32603);
    QCOMPARE(t.error()->message(), u"API rate limit exceeded"_s);

    QVERIFY(McpProtocolDetailedTask::fromJson(task(u"cancelled"_s)).isTerminal());
}

void McpProtocolDetailedTaskTest::shouldParseInputRequiredTask()
{
    QJsonObject obj = task(u"input_required"_s);
    const QJsonObject inputRequests{
        {"name"_L1,
         QJsonObject{{"method"_L1, u"elicitation/create"_s},
                     {"params"_L1, QJsonObject{{"mode"_L1, u"form"_s}, {"message"_L1, u"Your name?"_s}, {"requestedSchema"_L1, QJsonObject{}}}}}}};
    obj["inputRequests"_L1] = inputRequests;
    const McpProtocolDetailedTask t = McpProtocolDetailedTask::fromJson(obj);
    QVERIFY(!t.isTerminal());
    QCOMPARE(t.status(), McpProtocolUtils::TaskStatus::InputRequired);
    QCOMPARE(t.inputRequests(), inputRequests);
}

void McpProtocolDetailedTaskTest::shouldRejectMissingRequiredFields()
{
    for (const QString &key : {u"taskId"_s, u"status"_s}) {
        QJsonObject obj = task(u"working"_s);
        obj.remove(key);
        QCOMPARE(McpProtocolDetailedTask::fromJson(obj), McpProtocolDetailedTask());
    }
    QCOMPARE(McpProtocolDetailedTask::fromJson(task(u"unknown"_s)), McpProtocolDetailedTask());
    QJsonObject obj = task(u"working"_s);
    obj["taskId"_L1] = u""_s;
    QCOMPARE(McpProtocolDetailedTask::fromJson(obj), McpProtocolDetailedTask());
}

void McpProtocolDetailedTaskTest::shouldConvertToJson()
{
    QJsonObject obj = task(u"failed"_s);
    obj["statusMessage"_L1] = u"failed"_s;
    obj["error"_L1] = QJsonObject{{"code"_L1, -32603}, {"message"_L1, u"error"_s}};
    const McpProtocolDetailedTask t = McpProtocolDetailedTask::fromJson(obj);
    QCOMPARE(McpProtocolDetailedTask::toJson(t), obj);
    QCOMPARE(McpProtocolDetailedTask::fromJson(McpProtocolDetailedTask::toJson(t)), t);

    McpProtocolDetailedTask unlimited = t;
    unlimited.setTtlMs(std::nullopt);
    QVERIFY(McpProtocolDetailedTask::toJson(unlimited).value("ttlMs"_L1).isNull());
}

#include "moc_mcpprotocoldetailedtasktest.cpp"
