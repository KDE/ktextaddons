/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once
#include "textautogeneratetextmcpprotocolwidgets_export.h"
#include <QWidget>
#include <TextAutoGenerateTextMcpProtocolCore/McpServer>
class QLineEdit;
class QStackedWidget;
class KIconButton;
namespace TextAutoGenerateTextMcpProtocolWidgets
{
class SelectTypeComboBox;
class AddMcpServerRootsWidget;
class AddMcpSseServerWidget;
class AddMcpStdioServerWidget;
class AddMcpStreamableHttpServerWidget;

/*!
 * \class TextAutoGenerateTextMcpProtocolWidgets::AddMcpServerWidget
 * \brief The AddMcpServerWidget class.
 * \author Laurent Montel <montel@kde.org>
 * \inmodule TextAutoGenerateTextMcpProtocolWidgets
 * \inheaderfile TextAutoGenerateTextMcpProtocolWidgets/AddMcpServerWidget
 */
class TEXTAUTOGENERATETEXTMCPPROTOCOLWIDGETS_EXPORT AddMcpServerWidget : public QWidget
{
    Q_OBJECT
public:
    /*!
     * \brief AddMcpServerWidget
     * \param parent
     */
    explicit AddMcpServerWidget(QWidget *parent = nullptr);
    /*!
     */
    ~AddMcpServerWidget() override;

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

Q_SIGNALS:
    /*!
     * \brief buttonOkEnabled
     * \param state
     */
    void buttonOkEnabled(bool state);

private:
    TEXTAUTOGENERATETEXTMCPPROTOCOLWIDGETS_NO_EXPORT void checkValidSettings();
    TEXTAUTOGENERATETEXTMCPPROTOCOLWIDGETS_NO_EXPORT void changeType();
    TEXTAUTOGENERATETEXTMCPPROTOCOLWIDGETS_NO_EXPORT void updateWidget(TextAutoGenerateTextMcpProtocolCore::McpProtocolPlugin::TransportType type);
    QLineEdit *const mServerNameLineEdit;
    SelectTypeComboBox *const mSelectTypeComboBox;
    QStackedWidget *const mStackedWidget;
    AddMcpSseServerWidget *const mAddMcpSseServerWidget;
    AddMcpStdioServerWidget *const mAddMcpStdioServerWidget;
    AddMcpStreamableHttpServerWidget *const mAddMcpStreamableHttpServerWidget;
    AddMcpServerRootsWidget *const mAddMcpServerRootsWidget;
    KIconButton *const mIconName;
    TextAutoGenerateTextMcpProtocolCore::McpServer mServer;
};
}
