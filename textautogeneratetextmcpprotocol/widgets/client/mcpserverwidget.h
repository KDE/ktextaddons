/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once
#include "textautogeneratetextmcpprotocolwidgets_export.h"
#include <QWidget>
class QLineEdit;
namespace TextAutoGenerateTextMcpProtocolCore
{
class McpServerModel;
class McpRegistryServerInfo;
class McpServer;
}

namespace TextAutoGenerateTextMcpProtocolWidgets
{
class McpServerListView;
/*!
 * \class TextAutoGenerateTextMcpProtocolWidgets::McpServerWidget
 * \brief The McpServerWidget class.
 * \author Laurent Montel <montel@kde.org>
 * \inmodule TextAutoGenerateTextMcpProtocolWidgets
 * \inheaderfile TextAutoGenerateTextMcpProtocolWidgets/McpServerWidget
 */
class TEXTAUTOGENERATETEXTMCPPROTOCOLWIDGETS_EXPORT McpServerWidget : public QWidget
{
    Q_OBJECT
public:
    /*!
     * \brief McpServerWidget
     * \param manager
     * \param parent
     */
    explicit McpServerWidget(TextAutoGenerateTextMcpProtocolCore::McpServerModel *model, QWidget *parent = nullptr);
    /*!
     */
    ~McpServerWidget() override;

    /*!
     * \brief setConfigureToolsSupported
     * \param supported true to show action which emits configureToolsRequested()
     */
    void setConfigureToolsSupported(bool supported);

Q_SIGNALS:
    /*!
     * \brief settingsChanged
     */
    void settingsChanged();
    /*!
     * \brief configureToolsRequested
     * \param identifier server whose tools must be configured
     */
    void configureToolsRequested(const QByteArray &identifier);

private:
    TEXTAUTOGENERATETEXTMCPPROTOCOLWIDGETS_NO_EXPORT void slotAddServer();
    TEXTAUTOGENERATETEXTMCPPROTOCOLWIDGETS_NO_EXPORT void slotRemoveServer(const QByteArray &identifier);
    TEXTAUTOGENERATETEXTMCPPROTOCOLWIDGETS_NO_EXPORT void slotEditServer(const QByteArray &identifier);
    TEXTAUTOGENERATETEXTMCPPROTOCOLWIDGETS_NO_EXPORT void slotAddServerFromRegistry();
    TEXTAUTOGENERATETEXTMCPPROTOCOLWIDGETS_NO_EXPORT void slotImport();
    TEXTAUTOGENERATETEXTMCPPROTOCOLWIDGETS_NO_EXPORT void slotExportServer(const QByteArray &identifier);
    TEXTAUTOGENERATETEXTMCPPROTOCOLWIDGETS_NO_EXPORT void slotAddServerFromInstalledServers();
    [[nodiscard]] static TEXTAUTOGENERATETEXTMCPPROTOCOLWIDGETS_NO_EXPORT TextAutoGenerateTextMcpProtocolCore::McpServer
    convertMcpRegistryServerInfoToMcpServer(const TextAutoGenerateTextMcpProtocolCore::McpRegistryServerInfo &serverInfo);
    QLineEdit *const mSearchLineEdit;
    McpServerListView *const mMcpServerListView;
    TextAutoGenerateTextMcpProtocolCore::McpServerModel *const mModel;
};
}
