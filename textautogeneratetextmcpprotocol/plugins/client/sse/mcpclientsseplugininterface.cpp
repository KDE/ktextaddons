/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "mcpclientsseplugininterface.h"
#include "sse/mcpclientsse.h"

McpClientSsePluginInterface::McpClientSsePluginInterface(QObject *parent)
    : TextAutoGenerateTextMcpProtocolCore::McpProtocolPluginInterface{parent}
    , mClientSse(new McpClientSse(this, this))
{
    connect(mClientSse, &McpClientSse::started, this, &McpClientSsePluginInterface::started);
    connect(mClientSse, &McpClientSse::received, this, &McpClientSsePluginInterface::received);
    connect(mClientSse, &McpClientSse::error, this, &McpClientSsePluginInterface::error);
    connect(mClientSse, &McpClientSse::finished, this, &McpClientSsePluginInterface::finished);
}

McpClientSsePluginInterface::~McpClientSsePluginInterface() = default;

void McpClientSsePluginInterface::start()
{
    mClientSse->connection();
}

void McpClientSsePluginInterface::stop()
{
    mClientSse->stop();
}

void McpClientSsePluginInterface::send(const QJsonObject &obj)
{
    mClientSse->send(obj);
}

#include "moc_mcpclientsseplugininterface.cpp"
