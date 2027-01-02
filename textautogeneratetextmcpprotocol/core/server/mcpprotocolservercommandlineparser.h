/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include "textautogeneratetextmcpprotocolcore_export.h"
#include <QFlags>
#include <QList>
#include <QString>
class QCommandLineParser;
namespace TextAutoGenerateTextMcpProtocolCore
{
class McpProtocolTool;
/*!
 * \class TextAutoGenerateTextMcpProtocolCore::McpProtocolServerCommandLineParser
 * \brief Command line options shared by MCP servers
 * \inmodule TextAutoGenerateText
 * \inheaderfile TextAutoGenerateTextMcpProtocolCore/McpProtocolServerCommandLineParser
 *
 * Adds --list-tools, --list-tools-with-arguments and --tool-info to a QCommandLineParser,
 * plus the optional options selected by Options.
 *
 * \code
 * QCommandLineParser parser;
 * const McpProtocolServerCommandLineParser mcpParser(&parser, McpProtocolServerCommandLineParser::Option::Url);
 * parser.process(app);
 * if (mcpParser.toolsOptionRequested()) {
 *     const MyProtocolManager manager;
 *     mcpParser.printRequestedTools(manager.tools());
 *     return 0;
 * }
 * \endcode
 *
 * The QCommandLineParser must outlive this object.
 */
class TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT McpProtocolServerCommandLineParser
{
public:
    /*!
     * \value None Only the options which show tools.
     * \value Url --url <url>: url where server listens.
     * \value Replace --replace: replace an existing instance.
     * \value SelfTest --self-test: hidden option used by automated tests.
     * \value NoStateless --no-stateless: disable the stateless protocol (2026-07-28).
     */
    enum class Option : uint8_t {
        None = 0,
        Url = 1,
        Replace = 2,
        SelfTest = 4,
        NoStateless = 8,
    };
    Q_DECLARE_FLAGS(Options, Option)

    /*!
     * \value ListTools --list-tools
     * \value ListToolsWithArguments --list-tools-with-arguments
     * \value ToolInfo --tool-info <tool>
     * \value Url --url <url>
     * \value Replace --replace
     * \value SelfTest --self-test
     * \value NoStateless --no-stateless
     */
    enum class CommandLineName : uint8_t {
        ListTools = 0,
        ListToolsWithArguments,
        ToolInfo,
        Url,
        Replace,
        SelfTest,
        NoStateless,
    };

    /*!
     * Adds the options to \a parser.
     */
    explicit McpProtocolServerCommandLineParser(QCommandLineParser *parser, Options options = Option::None);
    ~McpProtocolServerCommandLineParser();

    /*!
     * Returns the option name of \a name, without leading dashes.
     */
    [[nodiscard]] static QString commandLineFromEnum(CommandLineName name);

    /*!
     * Returns true if --list-tools, --list-tools-with-arguments or --tool-info was set.
     * Call it after QCommandLineParser::process().
     */
    [[nodiscard]] bool toolsOptionRequested() const;

    /*!
     * Prints \a tools as requested by the command line on stdout.
     * Does nothing if toolsOptionRequested() returns false.
     */
    void printRequestedTools(const QList<McpProtocolTool> &tools) const;

    /*!
     * Returns the value of --url, empty if not set or if Option::Url was not given.
     */
    [[nodiscard]] QString url() const;

    /*!
     * Returns true if --replace was set and Option::Replace was given.
     */
    [[nodiscard]] bool replace() const;

    /*!
     * Returns true if --self-test was set and Option::SelfTest was given.
     */
    [[nodiscard]] bool selfTest() const;

    /*!
     * Returns true if --no-stateless was set and Option::NoStateless was given.
     *
     * \code
     * manager.setStatelessProtocolEnabled(!mcpParser.noStateless());
     * \endcode
     */
    [[nodiscard]] bool noStateless() const;

private:
    [[nodiscard]] bool isSet(CommandLineName name) const;
    QCommandLineParser *const mParser;
    const Options mOptions;
};
}
Q_DECLARE_OPERATORS_FOR_FLAGS(TextAutoGenerateTextMcpProtocolCore::McpProtocolServerCommandLineParser::Options)
