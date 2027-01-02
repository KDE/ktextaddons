/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include "mcpprotocolwidgets_private_export.h"
#include <QDialog>
namespace TextAutoGenerateTextMcpProtocolCore
{
class McpServer;
}
namespace TextAutoGenerateTextMcpProtocolWidgets
{
class AddMcpInstalledServersWidget;
class TEXTAUTOGENERATETEXTMCPPROTOCOLWIDGETS_TESTS_EXPORT AddMcpInstalledServersDialog : public QDialog
{
    Q_OBJECT
public:
    explicit AddMcpInstalledServersDialog(QWidget *parent = nullptr);
    ~AddMcpInstalledServersDialog() override;

    [[nodiscard]] TextAutoGenerateTextMcpProtocolCore::McpServer server() const;

private:
    AddMcpInstalledServersWidget *const mAddMcpInstalledServersWidget;
};
}
