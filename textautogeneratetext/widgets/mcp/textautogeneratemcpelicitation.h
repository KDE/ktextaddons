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
class TextAutoGenerateMcpToolsManager;
namespace TextAutoGenerateMcpElicitation
{
/*!
 * Ask user to answer elicitation requests of MCP servers.
 * \a dialogParent returns the parent of the dialog, its chatId is empty when the chat is unknown.
 */
TEXTAUTOGENERATETEXT_TESTS_EXPORT void installElicitationHandler(TextAutoGenerateMcpToolsManager *toolsManager,
                                                                 const std::function<QWidget *(const QByteArray &chatId)> &dialogParent);
}
}
