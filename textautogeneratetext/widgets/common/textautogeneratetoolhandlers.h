/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include "textautogeneratetext_private_export.h"
#include <QList>
#include <QObject>
#include <QPointer>
namespace TextAutoGenerateText
{
class TextAutoGenerateManager;
class TextAutoGenerateTextLineEditWidget;
/**
 * @brief The TextAutoGenerateToolHandlers class shows the questions of tools (confirmation, requests of MCP servers) to the user.
 * \author Laurent Montel <montel@kde.org>
 */
class TextAutoGenerateToolHandlers : public QObject
{
    Q_OBJECT
public:
    /*!
     * Shows the questions of tools used by the chat of \a lineEdit in its window.
     * It must be called before connecting to MCP servers.
     */
    static void addLineEdit(TextAutoGenerateManager *manager, TextAutoGenerateTextLineEditWidget *lineEdit);

private:
    TEXTAUTOGENERATETEXT_NO_EXPORT explicit TextAutoGenerateToolHandlers(TextAutoGenerateManager *manager);
    [[nodiscard]] TEXTAUTOGENERATETEXT_NO_EXPORT QWidget *dialogParent(const QByteArray &chatId) const;
    QList<QPointer<TextAutoGenerateTextLineEditWidget>> mLineEdits;
};
}
