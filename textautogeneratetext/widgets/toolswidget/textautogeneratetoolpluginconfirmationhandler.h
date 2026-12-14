/*
  SPDX-FileCopyrightText: 2026 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include "textautogeneratetext_private_export.h"
class QWidget;
namespace TextAutoGenerateText
{
class TextAutoGenerateTextToolPluginConfirmation;
namespace TextAutoGenerateToolPluginConfirmationHandler
{
/*!
 * Ask user before running a tool plugin which modifies data or runs commands (dialog parent: \a parent).
 */
TEXTAUTOGENERATETEXT_TESTS_EXPORT void installConfirmationHandler(TextAutoGenerateTextToolPluginConfirmation *confirmation, QWidget *parent);
}
}
