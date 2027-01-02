/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "mcpinstalledserverstest.h"
#include "importexport/mcpinstalledservers.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

QTEST_GUILESS_MAIN(McpInstalledServersTest)
using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;

namespace
{
void writeFile(const QString &path, const QByteArray &data)
{
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(data);
}
}

McpInstalledServersTest::McpInstalledServersTest(QObject *parent)
    : QObject{parent}
{
}

void McpInstalledServersTest::shouldLoadHttpServer()
{
    QTemporaryDir dir;
    const QString path = dir.filePath(u"foo.mcpserver.desktop"_s);
    writeFile(path,
              "[Desktop Entry]\nType=Service\nName=KDE Workspace MCP\nComment=Control the Plasma workspace\nIcon=plasma\n"
              "X-KDE-MCP-Transport=http\nX-KDE-MCP-Url=http://127.0.0.1:8765/mcp\nX-KDE-MCP-ConfigModule=plasma/kcms/kcm_foo\n");
    const McpInstalledServers::InstalledServer installed = McpInstalledServers::loadDesktopFile(path);
    QVERIFY(installed.server.isValid());
    QCOMPARE(installed.server.name(), u"KDE Workspace MCP"_s);
    QCOMPARE(installed.server.iconName(), u"plasma"_s);
    QCOMPARE(installed.server.transportType(), McpProtocolPlugin::TransportType::StreamableHttp);
    QCOMPARE(installed.server.settings().serverUrl(), QUrl(u"http://127.0.0.1:8765/mcp"_s));
    QCOMPARE(installed.server.configModule(), u"plasma/kcms/kcm_foo"_s);
    QCOMPARE(installed.comment, u"Control the Plasma workspace"_s);
    QCOMPARE(installed.fileName, path);
}

void McpInstalledServersTest::shouldLoadStdioServer()
{
    QTemporaryDir dir;
    const QString path = dir.filePath(u"foo.mcpserver.desktop"_s);
    writeFile(path, "[Desktop Entry]\nType=Service\nName=Stdio\nX-KDE-MCP-Transport=stdio\nX-KDE-MCP-Command=foo-mcp\nX-KDE-MCP-Arguments=--bar\n");
    const McpInstalledServers::InstalledServer installed = McpInstalledServers::loadDesktopFile(path);
    QVERIFY(installed.server.isValid());
    QCOMPARE(installed.server.transportType(), McpProtocolPlugin::TransportType::Stdio);
    QCOMPARE(installed.server.settings().command(), u"foo-mcp"_s);
    QCOMPARE(installed.server.settings().arguments(), u"--bar"_s);
    QVERIFY(installed.server.configModule().isEmpty());
}

void McpInstalledServersTest::shouldRejectInvalidFiles()
{
    QTemporaryDir dir;
    QVERIFY(!McpInstalledServers::loadDesktopFile(dir.filePath(u"missing.mcpserver.desktop"_s)).server.isValid());

    const QString noTransport = dir.filePath(u"a.mcpserver.desktop"_s);
    writeFile(noTransport, "[Desktop Entry]\nType=Service\nName=A\nX-KDE-MCP-Url=http://127.0.0.1:8765/mcp\n");
    QVERIFY(!McpInstalledServers::loadDesktopFile(noTransport).server.isValid());

    const QString noUrl = dir.filePath(u"b.mcpserver.desktop"_s);
    writeFile(noUrl, "[Desktop Entry]\nType=Service\nName=B\nX-KDE-MCP-Transport=http\n");
    QVERIFY(!McpInstalledServers::loadDesktopFile(noUrl).server.isValid());

    const QString noName = dir.filePath(u"c.mcpserver.desktop"_s);
    writeFile(noName, "[Desktop Entry]\nType=Service\nX-KDE-MCP-Transport=http\nX-KDE-MCP-Url=http://127.0.0.1:8765/mcp\n");
    QVERIFY(!McpInstalledServers::loadDesktopFile(noName).server.isValid());
}

void McpInstalledServersTest::shouldLoadDirectory()
{
    QTemporaryDir dir;
    writeFile(dir.filePath(u"a.mcpserver.desktop"_s), "[Desktop Entry]\nType=Service\nName=A\nX-KDE-MCP-Transport=sse\nX-KDE-MCP-Url=http://localhost/sse\n");
    writeFile(dir.filePath(u"b.mcpserver.desktop"_s), "[Desktop Entry]\nType=Service\nName=B\n");
    writeFile(dir.filePath(u"c.desktop"_s), "[Desktop Entry]\nType=Service\nName=C\nX-KDE-MCP-Transport=sse\nX-KDE-MCP-Url=http://localhost/sse\n");
    const QList<McpInstalledServers::InstalledServer> servers = McpInstalledServers::installedServers(dir.path());
    QCOMPARE(servers.count(), 1);
    QCOMPARE(servers.at(0).server.name(), u"A"_s);
    QCOMPARE(servers.at(0).server.transportType(), McpProtocolPlugin::TransportType::Sse);
}

#include "moc_mcpinstalledserverstest.cpp"
