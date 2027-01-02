/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once
#include "textautogeneratetextmcpprotocolwidgets_export.h"
#include <QDialog>

namespace TextAutoGenerateTextMcpProtocolCore
{
class McpServer;
}

namespace TextAutoGenerateTextMcpProtocolWidgets
{
class AddMcpServerWidget;
/*!
 * \class TextAutoGenerateTextMcpProtocolWidgets::AddMcpServerDialog
 * \brief The AddMcpServerDialog class.
 * \author Laurent Montel <montel@kde.org>
 * \inmodule TextAutoGenerateTextMcpProtocolWidgets
 * \inheaderfile TextAutoGenerateTextMcpProtocolWidgets/AddMcpServerDialog
 */
class TEXTAUTOGENERATETEXTMCPPROTOCOLWIDGETS_EXPORT AddMcpServerDialog : public QDialog
{
    Q_OBJECT
public:
    /*!
     * \brief AddMcpServerDialog
     * \param parent
     */
    explicit AddMcpServerDialog(QWidget *parent = nullptr);
    /*!
     */
    ~AddMcpServerDialog() override;

    /*!
     * \brief setServerInfo
     * \param server
     */
    void setServerInfo(const TextAutoGenerateTextMcpProtocolCore::McpServer &server);

    /*!
     * \brief serverInfo
     * \return
     */
    [[nodiscard]] TextAutoGenerateTextMcpProtocolCore::McpServer serverInfo() const;

private:
    AddMcpServerWidget *const mAddMcpServerWidget;
};
}
