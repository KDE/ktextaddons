/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once
#include "textautogeneratetextmcpprotocolcore_export.h"
#include <QList>
#include <TextAutoGenerateTextMcpProtocolCore/McpServer>
namespace TextAutoGenerateTextMcpProtocolCore
{
/*!
 * \class TextAutoGenerateTextMcpProtocolCore::McpInstalledServers
 * \brief Loads MCP servers declared by installed applications
 * (files ending with .mcpserver.desktop in <datadir>/mcp-servers).
 * \inmodule TextAutoGenerateTextMcpProtocolCore
 */
class TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT McpInstalledServers
{
public:
    /*!
     * \class TextAutoGenerateTextMcpProtocolCore::McpInstalledServers::InstalledServer
     * \inmodule TextAutoGenerateTextMcpProtocolCore
     * \inheaderfile mcpinstalledservers.h
     */
    struct TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT InstalledServer {
        /*!
         */
        McpServer server;
        /*!
         */
        QString comment;
        /*!
         */
        QString fileName;
    };

    /*!
     * Returns servers found in all generic data directories.
     * A file in a user directory hides the same file name in a system directory.
     */
    [[nodiscard]] static QList<InstalledServer> installedServers();
    /*!
     * Returns servers found in \a directory.
     */
    [[nodiscard]] static QList<InstalledServer> installedServers(const QString &directory);
    /*!
     * Converts desktop file \a fileName; server is invalid when the file is not supported.
     */
    [[nodiscard]] static InstalledServer loadDesktopFile(const QString &fileName);
};
}
