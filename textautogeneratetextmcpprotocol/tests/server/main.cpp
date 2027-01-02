/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include "mcptestserver.h"
#include "servermainwidget.h"
#include <QApplication>
#include <QCommandLineParser>
#include <QStandardPaths>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerCommandLineParser>
using namespace Qt::Literals::StringLiterals;

int main(int argc, char **argv)
{
    const QApplication app(argc, argv);
    QStandardPaths::setTestModeEnabled(true);
    QCommandLineParser parser;
    parser.addVersionOption();
    parser.addHelpOption();
    const QCommandLineOption urlOption(u"url"_s, u"Url where server listens."_s, u"url"_s, u"http://127.0.0.1:8765/mcp"_s);
    parser.addOption(urlOption);
    const QCommandLineOption tokenOption(u"token"_s, u"Bearer token required from clients (no authentication if empty)."_s, u"token"_s);
    parser.addOption(tokenOption);
    using TextAutoGenerateTextMcpProtocolCore::McpProtocolServerCommandLineParser;
    const McpProtocolServerCommandLineParser mcpParser(&parser, McpProtocolServerCommandLineParser::Option::NoStateless);
    parser.process(app);
    if (mcpParser.toolsOptionRequested()) {
        const McpTestServer server;
        mcpParser.printRequestedTools(server.tools());
        return 0;
    }

    ServerMainWidget w(parser.value(urlOption), parser.value(tokenOption), !mcpParser.noStateless());
    w.resize(800, 600);
    w.show();
    w.startServer();
    return app.exec();
}
