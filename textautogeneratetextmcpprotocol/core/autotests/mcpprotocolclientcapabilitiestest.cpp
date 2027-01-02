/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "mcpprotocolclientcapabilitiestest.h"
#include "impl/mcpprotocolclientcapabilities.h"
#include "impl/mcpprotocolutils.h"
#include <QJsonObject>
#include <QTest>
QTEST_GUILESS_MAIN(McpProtocolClientCapabilitiesTest)

McpProtocolClientCapabilitiesTest::McpProtocolClientCapabilitiesTest(QObject *parent)
    : QObject{parent}
{
}

void McpProtocolClientCapabilitiesTest::shouldhaveDefaultValues()
{
    using namespace TextAutoGenerateTextMcpProtocolCore;
    const McpProtocolClientCapabilities w;
    QVERIFY(!w.elicitation().has_value());
    QVERIFY(!w.roots().has_value());
    QVERIFY(!w.sampling().has_value());
    QVERIFY(!w.experimental().has_value());
    QVERIFY(!w.extensions().has_value());
    QVERIFY(!w.tasks().has_value());
    QVERIFY(!w.supportsExtension(McpProtocolUtils::tasksExtensionKey));
    QCOMPARE(McpProtocolClientCapabilities::toJson(w), QJsonObject{});
}

void McpProtocolClientCapabilitiesTest::shouldConvertExtensions()
{
    using namespace TextAutoGenerateTextMcpProtocolCore;
    using namespace Qt::Literals::StringLiterals;
    const QJsonObject obj{{"extensions"_L1, QJsonObject{{"io.modelcontextprotocol/tasks"_L1, QJsonObject{}}}}};
    const McpProtocolClientCapabilities capabilities = McpProtocolClientCapabilities::fromJson(obj);
    QVERIFY(capabilities.supportsExtension(McpProtocolUtils::tasksExtensionKey));
    QCOMPARE(capabilities.extensions()->count(), 1);
    QCOMPARE(McpProtocolClientCapabilities::toJson(capabilities), obj);

    McpProtocolClientCapabilities other;
    other.setExtensions(QMap<QString, QJsonObject>{{QString(McpProtocolUtils::tasksExtensionKey), QJsonObject{}}});
    QCOMPARE(other, capabilities);
}

#include "moc_mcpprotocolclientcapabilitiestest.cpp"
