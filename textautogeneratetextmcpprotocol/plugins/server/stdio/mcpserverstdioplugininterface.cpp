/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "mcpserverstdioplugininterface.h"
#include "stdio/mcpserverstdio.h"

McpServerStdioPluginInterface::McpServerStdioPluginInterface(QObject *parent)
    : TextAutoGenerateTextMcpProtocolCore::McpProtocolPluginInterface{parent}
    , mServerStdio(new McpServerStdio(this))
{
    connect(mServerStdio, &McpServerStdio::started, this, &McpServerStdioPluginInterface::started);
    connect(mServerStdio, &McpServerStdio::received, this, &McpServerStdioPluginInterface::received);
    connect(mServerStdio, &McpServerStdio::error, this, &McpServerStdioPluginInterface::error);
    connect(mServerStdio, &McpServerStdio::finished, this, &McpServerStdioPluginInterface::finished);
}

McpServerStdioPluginInterface::~McpServerStdioPluginInterface() = default;

bool McpServerStdioPluginInterface::canStart() const
{
    // Client launches server: no settings needed
    return true;
}

void McpServerStdioPluginInterface::start()
{
    mServerStdio->connection();
}

void McpServerStdioPluginInterface::stop()
{
    mServerStdio->stop();
}

void McpServerStdioPluginInterface::send(const QJsonObject &obj)
{
    mServerStdio->send(obj);
}

#include "moc_mcpserverstdioplugininterface.cpp"
