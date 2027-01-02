/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once
#include "textautogeneratetextmcpprotocolwidgets_export.h"
#include <QListView>
namespace TextAutoGenerateTextMcpProtocolCore
{
class McpServerModel;
}
namespace TextAutoGenerateTextMcpProtocolWidgets
{
class McpServerSortFilterProxyModel;
/*!
 * \class TextAutoGenerateTextMcpProtocolWidgets::McpServerListView
 * \brief The McpServerListView class.
 * \author Laurent Montel <montel@kde.org>
 * \inmodule TextAutoGenerateTextMcpProtocolWidgets
 * \inheaderfile TextAutoGenerateTextMcpProtocolWidgets/McpServerListView
 */
class TEXTAUTOGENERATETEXTMCPPROTOCOLWIDGETS_EXPORT McpServerListView : public QListView
{
    Q_OBJECT
public:
    /*!
     * \brief McpServerListView
     * \param model
     * \param parent
     */
    explicit McpServerListView(TextAutoGenerateTextMcpProtocolCore::McpServerModel *model, QWidget *parent = nullptr);
    /*!
     */
    ~McpServerListView() override;

    /*!
     * \brief slotSearchChanged
     * \param str
     */
    void slotSearchChanged(const QString &str);

    /*!
     * \brief setConfigureToolsSupported
     * \param supported true to show action which emits configureTools()
     */
    void setConfigureToolsSupported(bool supported);

Q_SIGNALS:
    /*!
     * \brief addServer
     */
    void addServer();
    /*!
     * \brief editServer
     * \param id
     */
    void editServer(const QByteArray &id);
    /*!
     * \brief removeServer
     * \param id
     */
    void removeServer(const QByteArray &id);
    /*!
     * \brief configureTools
     * \param id
     */
    void configureTools(const QByteArray &id);
    /*!
     * \brief addServer
     */
    void importServer();
    /*!
     * \brief exportServer
     */
    void exportServer(const QByteArray &id);

protected:
    /*!
     */
    void contextMenuEvent(QContextMenuEvent *event) override;

private:
    TEXTAUTOGENERATETEXTMCPPROTOCOLWIDGETS_NO_EXPORT void slotEditMcpServer(const QModelIndex &index);
    TEXTAUTOGENERATETEXTMCPPROTOCOLWIDGETS_NO_EXPORT void slotExportMcpServer(const QModelIndex &index);
    TEXTAUTOGENERATETEXTMCPPROTOCOLWIDGETS_NO_EXPORT void slotConfigureServer(const QString &configPath);
    McpServerSortFilterProxyModel *const mSortFilterProxyModel;
    bool mConfigureToolsSupported = false;
};
}
