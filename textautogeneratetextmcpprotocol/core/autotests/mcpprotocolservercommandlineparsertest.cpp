/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "mcpprotocolservercommandlineparsertest.h"
#include <QCommandLineParser>
#include <QTest>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerCommandLineParser>
QTEST_GUILESS_MAIN(McpProtocolServerCommandLineParserTest)
using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;

McpProtocolServerCommandLineParserTest::McpProtocolServerCommandLineParserTest(QObject *parent)
    : QObject{parent}
{
}

void McpProtocolServerCommandLineParserTest::shouldHaveCommandLineNames()
{
    using Name = McpProtocolServerCommandLineParser::CommandLineName;
    QCOMPARE(McpProtocolServerCommandLineParser::commandLineFromEnum(Name::ListTools), u"list-tools"_s);
    QCOMPARE(McpProtocolServerCommandLineParser::commandLineFromEnum(Name::ListToolsWithArguments), u"list-tools-with-arguments"_s);
    QCOMPARE(McpProtocolServerCommandLineParser::commandLineFromEnum(Name::ToolInfo), u"tool-info"_s);
    QCOMPARE(McpProtocolServerCommandLineParser::commandLineFromEnum(Name::Url), u"url"_s);
    QCOMPARE(McpProtocolServerCommandLineParser::commandLineFromEnum(Name::Replace), u"replace"_s);
    QCOMPARE(McpProtocolServerCommandLineParser::commandLineFromEnum(Name::SelfTest), u"self-test"_s);
    QCOMPARE(McpProtocolServerCommandLineParser::commandLineFromEnum(Name::NoStateless), u"no-stateless"_s);
}

void McpProtocolServerCommandLineParserTest::shouldHaveDefaultValues()
{
    QCommandLineParser parser;
    const McpProtocolServerCommandLineParser mcpParser(&parser,
                                                       McpProtocolServerCommandLineParser::Option::Url | McpProtocolServerCommandLineParser::Option::Replace
                                                           | McpProtocolServerCommandLineParser::Option::SelfTest
                                                           | McpProtocolServerCommandLineParser::Option::NoStateless);
    QVERIFY(parser.parse({u"app"_s}));
    QVERIFY(!mcpParser.toolsOptionRequested());
    QVERIFY(mcpParser.url().isEmpty());
    QVERIFY(!mcpParser.replace());
    QVERIFY(!mcpParser.selfTest());
    QVERIFY(!mcpParser.noStateless());
}

void McpProtocolServerCommandLineParserTest::shouldAddToolsOptionsOnly()
{
    QCommandLineParser parser;
    const McpProtocolServerCommandLineParser mcpParser(&parser);
    QVERIFY(parser.parse({u"app"_s, u"--list-tools"_s}));
    QVERIFY(mcpParser.toolsOptionRequested());
    QVERIFY(!parser.parse({u"app"_s, u"--url"_s, u"http://127.0.0.1:1/mcp"_s}));
    QVERIFY(!parser.parse({u"app"_s, u"--replace"_s}));
    QVERIFY(!parser.parse({u"app"_s, u"--self-test"_s}));
    QVERIFY(!parser.parse({u"app"_s, u"--no-stateless"_s}));
    QVERIFY(mcpParser.url().isEmpty());
    QVERIFY(!mcpParser.replace());
    QVERIFY(!mcpParser.selfTest());
    QVERIFY(!mcpParser.noStateless());
}

void McpProtocolServerCommandLineParserTest::shouldDetectToolsOption_data()
{
    QTest::addColumn<QStringList>("arguments");
    QTest::addColumn<bool>("requested");
    QTest::newRow("none") << QStringList{u"app"_s} << false;
    QTest::newRow("list-tools") << QStringList{u"app"_s, u"--list-tools"_s} << true;
    QTest::newRow("list-tools-with-arguments") << QStringList{u"app"_s, u"--list-tools-with-arguments"_s} << true;
    QTest::newRow("tool-info") << QStringList{u"app"_s, u"--tool-info"_s, u"foo"_s} << true;
    QTest::newRow("replace") << QStringList{u"app"_s, u"--replace"_s} << false;
}

void McpProtocolServerCommandLineParserTest::shouldDetectToolsOption()
{
    QFETCH(QStringList, arguments);
    QFETCH(bool, requested);
    QCommandLineParser parser;
    const McpProtocolServerCommandLineParser mcpParser(&parser, McpProtocolServerCommandLineParser::Option::Replace);
    QVERIFY(parser.parse(arguments));
    QCOMPARE(mcpParser.toolsOptionRequested(), requested);
}

void McpProtocolServerCommandLineParserTest::shouldReadOptionalOptions()
{
    QCommandLineParser parser;
    const McpProtocolServerCommandLineParser mcpParser(&parser,
                                                       McpProtocolServerCommandLineParser::Option::Url | McpProtocolServerCommandLineParser::Option::Replace
                                                           | McpProtocolServerCommandLineParser::Option::SelfTest
                                                           | McpProtocolServerCommandLineParser::Option::NoStateless);
    QVERIFY(parser.parse({u"app"_s, u"--url"_s, u"http://127.0.0.1:1/mcp"_s, u"--replace"_s, u"--self-test"_s, u"--no-stateless"_s}));
    QVERIFY(!mcpParser.toolsOptionRequested());
    QCOMPARE(mcpParser.url(), u"http://127.0.0.1:1/mcp"_s);
    QVERIFY(mcpParser.replace());
    QVERIFY(mcpParser.selfTest());
    QVERIFY(mcpParser.noStateless());
}

#include "moc_mcpprotocolservercommandlineparsertest.cpp"
