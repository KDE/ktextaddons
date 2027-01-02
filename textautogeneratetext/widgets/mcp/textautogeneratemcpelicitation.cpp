/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "textautogeneratemcpelicitation.h"
#include "core/mcp/textautogeneratemcptoolsmanager.h"
#include "widgets/mcp/textautogenerateelicitationdialog.h"
#include <QDesktopServices>
#include <QUrl>
#include <QWidget>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolElicitRequestURLParams>
#include <memory>

using namespace TextAutoGenerateText;

void TextAutoGenerateMcpElicitation::installElicitationHandler(TextAutoGenerateMcpToolsManager *toolsManager,
                                                               const std::function<QWidget *(const QByteArray &chatId)> &dialogParent)
{
    toolsManager->setElicitationHandler(
        [dialogParent, toolsManager](const TextAutoGenerateMcpToolsManager::ElicitationInfo &info,
                                     const std::function<void(const TextAutoGenerateTextMcpProtocolCore::McpProtocolElicitResult &)> &answer) {
            auto dlg = new TextAutoGenerateElicitationDialog(dialogParent(info.chatId));
            dlg->setAttribute(Qt::WA_DeleteOnClose);
            dlg->setServerName(info.serverName);
            dlg->setRequest(info.request);
            auto answered = std::make_shared<bool>(false);
            QObject::connect(dlg, &QDialog::finished, dlg, [dlg, answer, answered, params = info.request.params()]() {
                const TextAutoGenerateTextMcpProtocolCore::McpProtocolElicitResult result = dlg->elicitResult();
                // URL mode: user accepted to open URL (authorization, payment…)
                if (const auto urlParams = std::get_if<TextAutoGenerateTextMcpProtocolCore::McpProtocolElicitRequestURLParams>(&params);
                    urlParams && result.action() == TextAutoGenerateTextMcpProtocolCore::McpProtocolElicitResult::Action::Accept) {
                    if (const QUrl url(urlParams->url()); url.scheme() == u"https" || url.scheme() == u"http") {
                        QDesktopServices::openUrl(url);
                    }
                }
                *answered = true;
                answer(result);
            });
            // The parent can be deleted while the dialog is open: server must not wait forever
            QObject::connect(dlg, &QObject::destroyed, toolsManager, [answer, answered]() {
                if (!*answered) {
                    TextAutoGenerateTextMcpProtocolCore::McpProtocolElicitResult result;
                    result.setAction(TextAutoGenerateTextMcpProtocolCore::McpProtocolElicitResult::Action::Cancel);
                    answer(result);
                }
            });
            dlg->open();
        });
}
