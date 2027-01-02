/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "mcpprotocolplugininterface.h"

using namespace TextAutoGenerateTextMcpProtocolCore;
McpProtocolPluginInterface::McpProtocolPluginInterface(QObject *parent)
    : QObject{parent}
{
}

McpProtocolPluginInterface::~McpProtocolPluginInterface() = default;

void McpProtocolPluginInterface::setSettings(const McpProtocolSettings &settings)
{
    mProtocolSettings = settings;
}

bool McpProtocolPluginInterface::canStart() const
{
    return mProtocolSettings.isValid();
}

bool McpProtocolPluginInterface::cancelRequest([[maybe_unused]] const QJsonValue &id)
{
    return false;
}

McpProtocolSettings McpProtocolPluginInterface::protocolSettings() const
{
    return mProtocolSettings;
}

#include "moc_mcpprotocolplugininterface.cpp"
