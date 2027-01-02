/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "mcpinstalledservers.h"
#include "textautogeneratetextmcpprotocol_core_debug.h"
#include <KConfigGroup>
#include <KDesktopFile>
#include <QDir>
#include <QFileInfo>
#include <QSet>
#include <QStandardPaths>

using namespace TextAutoGenerateTextMcpProtocolCore;
using namespace Qt::Literals::StringLiterals;

namespace
{
constexpr QLatin1StringView mcpServersDirectory = "mcp-servers"_L1;
constexpr QLatin1StringView mcpServerSuffix = ".mcpserver.desktop"_L1;

QList<McpInstalledServers::InstalledServer> loadDirectory(const QString &directory, QSet<QString> &alreadyLoaded)
{
    QList<McpInstalledServers::InstalledServer> servers;
    const QFileInfoList files = QDir(directory).entryInfoList({u"*"_s + mcpServerSuffix}, QDir::Files | QDir::Readable, QDir::Name);
    for (const QFileInfo &info : files) {
        if (alreadyLoaded.contains(info.fileName())) {
            continue;
        }
        alreadyLoaded.insert(info.fileName());
        const McpInstalledServers::InstalledServer installed = McpInstalledServers::loadDesktopFile(info.absoluteFilePath());
        if (installed.server.isValid()) {
            servers.append(installed);
        }
    }
    return servers;
}
}

QList<McpInstalledServers::InstalledServer> McpInstalledServers::installedServers()
{
    QList<InstalledServer> servers;
    QSet<QString> alreadyLoaded;
    // Ordered from user to system directories
    const QStringList directories = QStandardPaths::locateAll(QStandardPaths::GenericDataLocation, mcpServersDirectory, QStandardPaths::LocateDirectory);
    for (const QString &directory : directories) {
        servers += loadDirectory(directory, alreadyLoaded);
    }
    return servers;
}

QList<McpInstalledServers::InstalledServer> McpInstalledServers::installedServers(const QString &directory)
{
    QSet<QString> alreadyLoaded;
    return loadDirectory(directory, alreadyLoaded);
}

McpInstalledServers::InstalledServer McpInstalledServers::loadDesktopFile(const QString &fileName)
{
    InstalledServer installed;
    installed.fileName = fileName;
    if (!KDesktopFile::isDesktopFile(fileName)) {
        return installed;
    }
    const KDesktopFile desktopFile(fileName);
    const KConfigGroup group = desktopFile.desktopGroup();
    const QString name = desktopFile.readName();
    if (name.isEmpty()) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Missing Name in" << fileName;
        return installed;
    }
    installed.comment = desktopFile.readComment();

    McpServer server;
    McpProtocolSettings settings;
    const QString transport = group.readEntry("X-KDE-MCP-Transport", QString()).toLower();
    if (transport == "http"_L1 || transport == "streamable-http"_L1 || transport == "sse"_L1) {
        const QUrl url(group.readEntry("X-KDE-MCP-Url", QString()));
        if (!url.isValid() || url.isRelative()) {
            qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Invalid X-KDE-MCP-Url in" << fileName;
            return installed;
        }
        server.setTransportType(transport == "sse"_L1 ? McpProtocolPlugin::TransportType::Sse : McpProtocolPlugin::TransportType::StreamableHttp);
        settings.setServerUrl(url);
    } else if (transport == "stdio"_L1) {
        const QString command = group.readEntry("X-KDE-MCP-Command", QString());
        if (command.isEmpty()) {
            qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Missing X-KDE-MCP-Command in" << fileName;
            return installed;
        }
        server.setTransportType(McpProtocolPlugin::TransportType::Stdio);
        settings.setCommand(command);
        settings.setArguments(group.readEntry("X-KDE-MCP-Arguments", QString()));
    } else {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Unsupported X-KDE-MCP-Transport" << transport << "in" << fileName;
        return installed;
    }
    const QString configModule = group.readEntry("X-KDE-MCP-ConfigModule", QString());
    server.setConfigModule(configModule);
    server.createUniqueIdentifier();
    server.setName(name);
    server.setIconName(desktopFile.readIcon());
    server.setSettings(settings);
    installed.server = server;
    return installed;
}
