/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "mcpclientstreamablehttpplugininterface.h"
#include "streamablehttp/mcpclientstreamablehttp.h"

McpClientStreamableHttpPluginInterface::McpClientStreamableHttpPluginInterface(QObject *parent)
    : TextAutoGenerateTextMcpProtocolCore::McpProtocolPluginInterface{parent}
    , mClientStreamableHttp(new McpClientStreamableHttp(this, this))
{
    connect(mClientStreamableHttp, &McpClientStreamableHttp::started, this, &McpClientStreamableHttpPluginInterface::started);
    connect(mClientStreamableHttp, &McpClientStreamableHttp::received, this, &McpClientStreamableHttpPluginInterface::received);
    connect(mClientStreamableHttp, &McpClientStreamableHttp::error, this, &McpClientStreamableHttpPluginInterface::error);
    connect(mClientStreamableHttp, &McpClientStreamableHttp::finished, this, &McpClientStreamableHttpPluginInterface::finished);
}

McpClientStreamableHttpPluginInterface::~McpClientStreamableHttpPluginInterface() = default;

void McpClientStreamableHttpPluginInterface::start()
{
    mClientStreamableHttp->connection();
}

void McpClientStreamableHttpPluginInterface::stop()
{
    mClientStreamableHttp->stop();
}

void McpClientStreamableHttpPluginInterface::send(const QJsonObject &obj)
{
    mClientStreamableHttp->send(obj);
}

bool McpClientStreamableHttpPluginInterface::cancelRequest(const QJsonValue &id)
{
    // Closing the stream is the cancellation: there is nothing left to cancel when it's already closed
    mClientStreamableHttp->cancelRequest(id);
    return true;
}

#include "moc_mcpclientstreamablehttpplugininterface.cpp"
