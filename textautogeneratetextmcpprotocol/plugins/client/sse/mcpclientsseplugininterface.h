/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once
#include "common/mcpprotocolplugininterface.h"
#include "mcpprotocolclientplugin_export.h"
class McpClientSse;
class MCPPROTOCOLCLIENTPLUGIN_EXPORT McpClientSsePluginInterface : public TextAutoGenerateTextMcpProtocolCore::McpProtocolPluginInterface
{
    Q_OBJECT
public:
    explicit McpClientSsePluginInterface(QObject *parent = nullptr);
    ~McpClientSsePluginInterface() override;
    void start() override;
    void stop() override;

    void send(const QJsonObject &obj) override;

private:
    McpClientSse *const mClientSse;
};
