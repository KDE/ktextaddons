/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "textautogeneratemcpsampling.h"
#include "core/mcp/textautogeneratemcptoolsmanager.h"
#include "widgets/mcp/textautogeneratesamplingdialog.h"
#include <QWidget>
#include <memory>

using namespace TextAutoGenerateText;

void TextAutoGenerateMcpSampling::installSamplingHandler(TextAutoGenerateMcpToolsManager *toolsManager,
                                                         const std::function<QWidget *(const QByteArray &chatId)> &dialogParent)
{
    toolsManager->setSamplingHandler(
        [dialogParent, toolsManager](const TextAutoGenerateMcpToolsManager::SamplingInfo &info, const std::function<void(bool accepted)> &answer) {
            auto dlg = new TextAutoGenerateSamplingDialog(dialogParent(info.chatId));
            dlg->setAttribute(Qt::WA_DeleteOnClose);
            dlg->setServerName(info.serverName);
            dlg->setRequest(info.request);
            auto answered = std::make_shared<bool>(false);
            QObject::connect(dlg, &QDialog::finished, dlg, [answer, answered](int result) {
                *answered = true;
                answer(result == QDialog::Accepted);
            });
            // The parent can be deleted while the dialog is open: server must not wait forever
            QObject::connect(dlg, &QObject::destroyed, toolsManager, [answer, answered]() {
                if (!*answered) {
                    answer(false);
                }
            });
            dlg->open();
        });
}
