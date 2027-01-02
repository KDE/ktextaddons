/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include "common/mcpprotocolplugin.h"
#include <QList>
#include <QVariant>
namespace TextAutoGenerateTextMcpProtocolCore
{
class McpProtocolPluginInterface;
}
class McpServerPlugin : public TextAutoGenerateTextMcpProtocolCore::McpProtocolPlugin
{
    Q_OBJECT
public:
    explicit McpServerPlugin(QObject *parent = nullptr, const QList<QVariant> & = {});
    ~McpServerPlugin() override;

    /*!
     */
    [[nodiscard]] TextAutoGenerateTextMcpProtocolCore::McpProtocolPluginInterface *
    createInterface(TextAutoGenerateTextMcpProtocolCore::McpProtocolPlugin::TransportType type, QObject *parent) override;
};
