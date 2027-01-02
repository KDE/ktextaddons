/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "mcpprotocolupdatetaskrequesttest.h"
#include "impl/mcpprotocolupdatetaskrequest.h"
#include <QJsonObject>
#include <QTest>
QTEST_GUILESS_MAIN(McpProtocolUpdateTaskRequestTest)
using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;

namespace
{
QJsonObject validRequest()
{
    const QJsonObject inputResponses{{"name"_L1, QJsonObject{{"action"_L1, u"accept"_s}, {"content"_L1, QJsonObject{{"input"_L1, u"Bob"_s}}}}}};
    return QJsonObject{{"jsonrpc"_L1, u"2.0"_s},
                       {"id"_L1, 3},
                       {"method"_L1, u"tasks/update"_s},
                       {"params"_L1, QJsonObject{{"taskId"_L1, u"task-1"_s}, {"inputResponses"_L1, inputResponses}}}};
}
}

McpProtocolUpdateTaskRequestTest::McpProtocolUpdateTaskRequestTest(QObject *parent)
    : QObject{parent}
{
}

void McpProtocolUpdateTaskRequestTest::shouldHaveDefaultValues()
{
    const McpProtocolUpdateTaskRequest w;
    QCOMPARE(McpProtocolUpdateTaskRequest::type(), "tasks/update"_ba);
    QVERIFY(w.params().taskId().isEmpty());
    QVERIFY(w.params().inputResponses().isEmpty());
}

void McpProtocolUpdateTaskRequestTest::shouldConvertToJson()
{
    const QJsonObject obj = validRequest();
    const McpProtocolUpdateTaskRequest request = McpProtocolUpdateTaskRequest::fromJson(obj);
    QVERIFY(request != McpProtocolUpdateTaskRequest());
    QCOMPARE(request.params().taskId(), u"task-1"_s);
    QCOMPARE(request.params().inputResponses().value("name"_L1).toObject().value("action"_L1).toString(), u"accept"_s);
    QCOMPARE(McpProtocolUpdateTaskRequest::toJson(request), obj);
}

void McpProtocolUpdateTaskRequestTest::shouldRejectMissingRequiredFields()
{
    const QJsonObject valid = validRequest();
    for (const QString &key : {u"id"_s, u"params"_s, u"method"_s, u"jsonrpc"_s}) {
        QJsonObject obj = valid;
        obj.remove(key);
        QCOMPARE(McpProtocolUpdateTaskRequest::fromJson(obj), McpProtocolUpdateTaskRequest());
    }
    for (const QString &key : {u"taskId"_s, u"inputResponses"_s}) {
        QJsonObject obj = valid;
        QJsonObject params = obj.value("params"_L1).toObject();
        params.remove(key);
        obj["params"_L1] = params;
        QCOMPARE(McpProtocolUpdateTaskRequest::fromJson(obj), McpProtocolUpdateTaskRequest());
    }
}

#include "moc_mcpprotocolupdatetaskrequesttest.cpp"
