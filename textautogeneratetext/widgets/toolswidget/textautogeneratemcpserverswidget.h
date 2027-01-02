/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include "textautogeneratetext_private_export.h"
#include <QHash>
#include <QSet>
#include <QWidget>
#include <utility>
class QTreeWidget;
class QTreeWidgetItem;
namespace TextAutoGenerateText
{
class TextAutoGenerateManager;
/*!
 * Enabled MCP servers with their tools; a server checks or unchecks all its tools.
 */
class TEXTAUTOGENERATETEXT_TESTS_EXPORT TextAutoGenerateMcpServersWidget : public QWidget
{
    Q_OBJECT
public:
    explicit TextAutoGenerateMcpServersWidget(TextAutoGenerateText::TextAutoGenerateManager *manager, QWidget *parent = nullptr);
    ~TextAutoGenerateMcpServersWidget() override;

    [[nodiscard]] bool isEmpty() const;

    /*!
     * Returns one identifier by server when all its tools are checked, otherwise one identifier by checked tool.
     * Tools which are not provided anymore by a connected server are ignored.
     */
    [[nodiscard]] QList<QByteArray> checkedTools() const;
    /*!
     * Checks \a identifiers and unchecks other tools, without emitting checkedToolsChanged().
     */
    void setCheckedTools(const QList<QByteArray> &identifiers);

    /*!
     * Returns name and status of each checked server.
     */
    [[nodiscard]] QStringList checkedServersDescription() const;

    [[nodiscard]] QSize sizeHint() const override;

Q_SIGNALS:
    /*!
     * Emitted when the user checks or unchecks \a serverIdentifier or one of its tools.
     */
    void checkedToolsChanged(const QByteArray &serverIdentifier);
    /*!
     * Emitted when the list of servers or the status of a server changes.
     */
    void serversChanged();

private:
    TEXTAUTOGENERATETEXT_NO_EXPORT void fillServers();
    TEXTAUTOGENERATETEXT_NO_EXPORT void updateServers();
    TEXTAUTOGENERATETEXT_NO_EXPORT void connectCheckedServers();
    TEXTAUTOGENERATETEXT_NO_EXPORT void slotGroupExpanded(const QTreeWidgetItem *item, bool expanded);
    TEXTAUTOGENERATETEXT_NO_EXPORT void updateServer(const QByteArray &serverIdentifier);
    TEXTAUTOGENERATETEXT_NO_EXPORT void fillTools(QTreeWidgetItem *serverItem);
    TEXTAUTOGENERATETEXT_NO_EXPORT void updateServerState(QTreeWidgetItem *serverItem);
    TEXTAUTOGENERATETEXT_NO_EXPORT void updateCheckStates(QTreeWidgetItem *serverItem);
    TEXTAUTOGENERATETEXT_NO_EXPORT void slotItemChanged(QTreeWidgetItem *item, int column);
    [[nodiscard]] TEXTAUTOGENERATETEXT_NO_EXPORT QTreeWidgetItem *serverItem(const QByteArray &serverIdentifier) const;
    [[nodiscard]] TEXTAUTOGENERATETEXT_NO_EXPORT bool hasServer(const QByteArray &serverIdentifier) const;
    [[nodiscard]] TEXTAUTOGENERATETEXT_NO_EXPORT bool toolsAreLoaded(const QByteArray &serverIdentifier) const;
    QTreeWidget *const mTreeWidget;
    TextAutoGenerateText::TextAutoGenerateManager *const mManager;
    QSet<QByteArray> mCheckedServers;
    // Tools checked by server, all tools are checked when a checked server is not in list
    QHash<QByteArray, QStringList> mCheckedTools;
    // Server and name of groups collapsed by the user
    QSet<std::pair<QByteArray, QString>> mCollapsedGroups;
    bool mUpdating = false;
};
}
