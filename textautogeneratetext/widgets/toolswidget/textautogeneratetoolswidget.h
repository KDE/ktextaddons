/*
  SPDX-FileCopyrightText: 2025-2026 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include "textautogeneratetext_private_export.h"
#include <QHash>
#include <QWidget>
class QToolButton;
namespace TextAutoGenerateText
{
class TextAutoGenerateManager;
class TextAutoGenerateToolsCategoryWidget;
class TEXTAUTOGENERATETEXT_TESTS_EXPORT TextAutoGenerateToolsWidget : public QWidget
{
    Q_OBJECT
public:
    explicit TextAutoGenerateToolsWidget(TextAutoGenerateText::TextAutoGenerateManager *manager = nullptr, QWidget *parent = nullptr);
    ~TextAutoGenerateToolsWidget() override;

    [[nodiscard]] QList<QByteArray> generateListOfActiveTools() const;

    void setActivatedTools(const QList<QByteArray> &lst);
    void setDefaultActivatedTools();

private:
    [[nodiscard]] TEXTAUTOGENERATETEXT_NO_EXPORT QList<QByteArray> defaultActivatedTools() const;
    TEXTAUTOGENERATETEXT_NO_EXPORT void saveDefaultActivatedTools(const QList<QByteArray> &lst);
    TEXTAUTOGENERATETEXT_NO_EXPORT void saveLocalToolsActivated();
    TEXTAUTOGENERATETEXT_NO_EXPORT void disableTools();
    TEXTAUTOGENERATETEXT_NO_EXPORT void updateLocalToolsButton();
    TEXTAUTOGENERATETEXT_NO_EXPORT void createMcpServerButtons();
    TEXTAUTOGENERATETEXT_NO_EXPORT void updateMcpServerButton(const QByteArray &serverIdentifier);
    TEXTAUTOGENERATETEXT_NO_EXPORT void fillMcpToolsMenu(QToolButton *button, const QByteArray &serverIdentifier, const QString &status);
    TEXTAUTOGENERATETEXT_NO_EXPORT void slotMcpToolToggled(QToolButton *button, const QByteArray &serverIdentifier);
    TEXTAUTOGENERATETEXT_NO_EXPORT void changeMcpServerActivated(const QByteArray &serverIdentifier, bool state);
    QToolButton *mLocalToolsButton = nullptr;
    TextAutoGenerateToolsCategoryWidget *mCategoryWidget = nullptr;
    // One button by MCP server
    QList<QToolButton *> mMcpServerButtons;
    // Tools selected by MCP server, all tools are used when server is not in list
    QHash<QByteArray, QStringList> mMcpSelectedTools;
    TextAutoGenerateText::TextAutoGenerateManager *const mManager;
    bool mInitialized = false;
};
}
