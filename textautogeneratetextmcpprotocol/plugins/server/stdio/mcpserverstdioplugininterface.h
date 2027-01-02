/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once
#include "common/mcpprotocolplugininterface.h"
#include "mcpprotocolserverplugin_export.h"
class McpServerStdio;
class MCPPROTOCOLSERVERPLUGIN_EXPORT McpServerStdioPluginInterface : public TextAutoGenerateTextMcpProtocolCore::McpProtocolPluginInterface
{
    Q_OBJECT
public:
    explicit McpServerStdioPluginInterface(QObject *parent = nullptr);
    ~McpServerStdioPluginInterface() override;

    void start() override;
    void stop() override;
    [[nodiscard]] bool canStart() const override;

    void send(const QJsonObject &obj) override;

private:
    McpServerStdio *const mServerStdio;
};
