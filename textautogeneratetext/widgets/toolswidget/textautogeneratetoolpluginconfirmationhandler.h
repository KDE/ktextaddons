/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include "textautogeneratetext_private_export.h"
#include <QByteArray>
#include <functional>
class QWidget;
namespace TextAutoGenerateText
{
class TextAutoGenerateTextToolPluginConfirmation;
namespace TextAutoGenerateToolPluginConfirmationHandler
{
/*!
 * Ask user before running a tool plugin which modifies data or runs commands.
 * \a dialogParent returns the parent of the dialog, its chatId is empty when the chat is unknown.
 */
TEXTAUTOGENERATETEXT_TESTS_EXPORT void installConfirmationHandler(TextAutoGenerateTextToolPluginConfirmation *confirmation,
                                                                  const std::function<QWidget *(const QByteArray &chatId)> &dialogParent);
}
}
