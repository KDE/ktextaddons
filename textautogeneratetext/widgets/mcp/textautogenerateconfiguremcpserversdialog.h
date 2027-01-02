/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include "textautogeneratetext_private_export.h"
#include <QDialog>
namespace TextAutoGenerateText
{
class TextAutoGenerateManager;
class TextAutoGenerateTextConfigureMcpServersWidget;
/*!
 * Configures MCP servers; changes are saved when the dialog is accepted.
 */
class TEXTAUTOGENERATETEXT_TESTS_EXPORT TextAutoGenerateConfigureMcpServersDialog : public QDialog
{
    Q_OBJECT
public:
    explicit TextAutoGenerateConfigureMcpServersDialog(TextAutoGenerateText::TextAutoGenerateManager *manager, QWidget *parent = nullptr);
    ~TextAutoGenerateConfigureMcpServersDialog() override;

    void accept() override;

private:
    TextAutoGenerateTextConfigureMcpServersWidget *const mConfigureMcpServersWidget;
};
}
