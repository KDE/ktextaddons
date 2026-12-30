/*
  SPDX-FileCopyrightText: 2025-2026 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include "textautogeneratetext_private_export.h"
#include <QWidget>
class QAction;
class QToolButton;
namespace TextAutoGenerateText
{
class TextAutoGenerateManager;
class TextAutoGenerateMcpServersWidget;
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
    TEXTAUTOGENERATETEXT_NO_EXPORT void saveMcpToolsActivated(const QByteArray &serverIdentifier);
    TEXTAUTOGENERATETEXT_NO_EXPORT void updateLocalToolsButton();
    TEXTAUTOGENERATETEXT_NO_EXPORT void updateMcpServersButton();
    TEXTAUTOGENERATETEXT_NO_EXPORT void slotConfigureMcpServers();
    [[nodiscard]] TEXTAUTOGENERATETEXT_NO_EXPORT QToolButton *createMenuButton(QWidget *menuWidget);
    QToolButton *mLocalToolsButton = nullptr;
    TextAutoGenerateToolsCategoryWidget *mCategoryWidget = nullptr;
    QToolButton *mMcpServersButton = nullptr;
    TextAutoGenerateMcpServersWidget *mMcpServersWidget = nullptr;
    QAction *mMcpServersAction = nullptr;
    QAction *mNoMcpServerAction = nullptr;
    TextAutoGenerateText::TextAutoGenerateManager *const mManager;
};
}
