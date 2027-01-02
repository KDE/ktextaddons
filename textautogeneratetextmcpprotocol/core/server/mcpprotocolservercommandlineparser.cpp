/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "mcpprotocolservercommandlineparser.h"
#include "mcpprotocolserverutils.h"
#include <KLocalizedString>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolTool>

using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;

McpProtocolServerCommandLineParser::McpProtocolServerCommandLineParser(QCommandLineParser *parser, Options options)
    : mParser(parser)
    , mOptions(options)
{
    Q_ASSERT(mParser);
    if (mOptions & Option::Url) {
        mParser->addOption(QCommandLineOption(commandLineFromEnum(CommandLineName::Url), i18nc("@info:shell", "Url where server listens."), u"url"_s));
    }
    mParser->addOption(QCommandLineOption(commandLineFromEnum(CommandLineName::ListTools), i18nc("@info:shell", "List supported MCP tools and exit.")));
    mParser->addOption(QCommandLineOption(commandLineFromEnum(CommandLineName::ListToolsWithArguments),
                                          i18nc("@info:shell", "List supported MCP tools with their arguments and exit.")));
    mParser->addOption(QCommandLineOption(commandLineFromEnum(CommandLineName::ToolInfo),
                                          i18nc("@info:shell", "Show the description and arguments of the given MCP tool and exit."),
                                          u"tool"_s));
    if (mOptions & Option::Replace) {
        mParser->addOption(QCommandLineOption(commandLineFromEnum(CommandLineName::Replace), i18nc("@info:shell", "Replace an existing instance.")));
    }
    if (mOptions & Option::SelfTest) {
        QCommandLineOption selfTestOption(commandLineFromEnum(CommandLineName::SelfTest), u"internal, for automated testing"_s);
        selfTestOption.setFlags(QCommandLineOption::HiddenFromHelp);
        mParser->addOption(selfTestOption);
    }
    if (mOptions & Option::NoStateless) {
        mParser->addOption(QCommandLineOption(commandLineFromEnum(CommandLineName::NoStateless),
                                              i18nc("@info:shell", "Disable the stateless MCP protocol (2026-07-28): clients must open a session.")));
    }
}

McpProtocolServerCommandLineParser::~McpProtocolServerCommandLineParser() = default;

QString McpProtocolServerCommandLineParser::commandLineFromEnum(CommandLineName name)
{
    switch (name) {
    case CommandLineName::ListTools:
        return u"list-tools"_s;
    case CommandLineName::ListToolsWithArguments:
        return u"list-tools-with-arguments"_s;
    case CommandLineName::ToolInfo:
        return u"tool-info"_s;
    case CommandLineName::Url:
        return u"url"_s;
    case CommandLineName::Replace:
        return u"replace"_s;
    case CommandLineName::SelfTest:
        return u"self-test"_s;
    case CommandLineName::NoStateless:
        return u"no-stateless"_s;
    }
    return {};
}

bool McpProtocolServerCommandLineParser::isSet(CommandLineName name) const
{
    return mParser->isSet(commandLineFromEnum(name));
}

bool McpProtocolServerCommandLineParser::toolsOptionRequested() const
{
    return isSet(CommandLineName::ListTools) || isSet(CommandLineName::ListToolsWithArguments) || isSet(CommandLineName::ToolInfo);
}

void McpProtocolServerCommandLineParser::printRequestedTools(const QList<McpProtocolTool> &tools) const
{
    if (isSet(CommandLineName::ToolInfo)) {
        McpProtocolServerUtils::printToolWithArguments(tools, mParser->value(commandLineFromEnum(CommandLineName::ToolInfo)));
    } else if (isSet(CommandLineName::ListToolsWithArguments)) {
        McpProtocolServerUtils::printToolsWithArguments(tools);
    } else if (isSet(CommandLineName::ListTools)) {
        McpProtocolServerUtils::printTools(tools);
    }
}

QString McpProtocolServerCommandLineParser::url() const
{
    if (!(mOptions & Option::Url)) {
        return {};
    }
    return mParser->value(commandLineFromEnum(CommandLineName::Url));
}

bool McpProtocolServerCommandLineParser::replace() const
{
    return (mOptions & Option::Replace) && isSet(CommandLineName::Replace);
}

bool McpProtocolServerCommandLineParser::selfTest() const
{
    return (mOptions & Option::SelfTest) && isSet(CommandLineName::SelfTest);
}

bool McpProtocolServerCommandLineParser::noStateless() const
{
    return (mOptions & Option::NoStateless) && isSet(CommandLineName::NoStateless);
}
