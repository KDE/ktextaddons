/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include "core/tools/textautogeneratetexttoolpluginmanager.h"
#include "textautogeneratetext_private_export.h"
#include <QWidget>
class QTreeWidget;
class QTreeWidgetItem;
namespace TextAutoGenerateText
{
/*!
 * Tools grouped by category; a category checks or unchecks all its tools.
 */
class TEXTAUTOGENERATETEXT_TESTS_EXPORT TextAutoGenerateToolsCategoryWidget : public QWidget
{
    Q_OBJECT
public:
    explicit TextAutoGenerateToolsCategoryWidget(QWidget *parent = nullptr);
    ~TextAutoGenerateToolsCategoryWidget() override;

    void setTools(const QList<TextAutoGenerateTextToolPluginManager::PluginToolInfo> &tools);

    [[nodiscard]] bool hasTool(const QByteArray &identifier) const;

    [[nodiscard]] QList<QByteArray> checkedTools() const;
    /*!
     * Checks \a identifiers and unchecks other tools, without emitting checkedToolsChanged().
     */
    void setCheckedTools(const QList<QByteArray> &identifiers);

    /*!
     * \brief checkedToolsName
     * \return
     */
    [[nodiscard]] QList<QString> checkedToolsName() const;
Q_SIGNALS:
    /*!
     * Emitted when the user checks or unchecks a tool.
     */
    void checkedToolsChanged();

private:
    [[nodiscard]] TEXTAUTOGENERATETEXT_NO_EXPORT QList<QTreeWidgetItem *> toolItems() const;
    QTreeWidget *const mTreeWidget;
    bool mUpdating = false;
};
}
