/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "textautogeneratetoolhandlers.h"
#include "core/textautogeneratemanager.h"
#include "widgets/common/textautogeneratetextlineeditwidget.h"
#include "widgets/mcp/textautogeneratemcpelicitation.h"
#include "widgets/mcp/textautogeneratemcpsampling.h"
#include "widgets/mcp/textautogeneratemcptoolconfirmation.h"
#include "widgets/toolswidget/textautogeneratetoolpluginconfirmationhandler.h"

using namespace TextAutoGenerateText;

TextAutoGenerateToolHandlers::TextAutoGenerateToolHandlers(TextAutoGenerateManager *manager)
    : QObject{manager}
{
    const auto parentProvider = [this](const QByteArray &chatId) {
        return dialogParent(chatId);
    };
    // Ask user before running tools of MCP servers
    TextAutoGenerateMcpToolConfirmation::installConfirmationHandler(manager->textAutoGenerateMcpToolsManager(), parentProvider);
    // Ask user before running tool plugins which modify data or run commands
    TextAutoGenerateToolPluginConfirmationHandler::installConfirmationHandler(manager->textAutoGenerateTextToolPluginConfirmation(), parentProvider);
    // Ask user to answer requests of MCP servers
    TextAutoGenerateMcpElicitation::installElicitationHandler(manager->textAutoGenerateMcpToolsManager(), parentProvider);
    // Ask user before sending sampling requests of MCP servers to LLM
    TextAutoGenerateMcpSampling::installSamplingHandler(manager->textAutoGenerateMcpToolsManager(), parentProvider);
}

void TextAutoGenerateToolHandlers::addLineEdit(TextAutoGenerateManager *manager, TextAutoGenerateTextLineEditWidget *lineEdit)
{
    auto handlers = manager->findChild<TextAutoGenerateToolHandlers *>(Qt::FindDirectChildrenOnly);
    if (!handlers) {
        handlers = new TextAutoGenerateToolHandlers(manager);
    }
    handlers->mLineEdits.removeAll(nullptr);
    handlers->mLineEdits.append(lineEdit);
}

QWidget *TextAutoGenerateToolHandlers::dialogParent(const QByteArray &chatId) const
{
    QWidget *mainWindow = nullptr;
    QWidget *firstWindow = nullptr;
    for (const auto &lineEdit : mLineEdits) {
        if (!lineEdit) {
            continue;
        }
        if (!chatId.isEmpty() && lineEdit->chatId() == chatId) {
            // Not the line edit: it can be disabled while a dialog is open, which would disable its child dialogs too
            return lineEdit->window();
        }
        // Quick Ask only shows its own chat, the main window can show all chats
        if (!mainWindow && lineEdit->chatId().isEmpty()) {
            mainWindow = lineEdit->window();
        }
        if (!firstWindow) {
            firstWindow = lineEdit->window();
        }
    }
    return mainWindow ? mainWindow : firstWindow;
}

#include "moc_textautogeneratetoolhandlers.cpp"
