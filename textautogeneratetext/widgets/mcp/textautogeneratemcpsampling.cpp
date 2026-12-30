/*
  SPDX-FileCopyrightText: 2026 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "textautogeneratemcpsampling.h"
#include "core/mcp/textautogeneratemcptoolsmanager.h"
#include "widgets/mcp/textautogeneratesamplingdialog.h"
#include <QPointer>
#include <QWidget>

using namespace TextAutoGenerateText;

void TextAutoGenerateMcpSampling::installSamplingHandler(TextAutoGenerateMcpToolsManager *toolsManager, QWidget *parent)
{
    const QPointer<QWidget> parentWidget(parent);
    toolsManager->setSamplingHandler(
        [parentWidget](const TextAutoGenerateMcpToolsManager::SamplingInfo &info, const std::function<void(bool accepted)> &answer) {
            // The parent can be disabled while the dialog is open, which would disable the dialog too
            QWidget *const dialogParent = parentWidget ? parentWidget->window() : nullptr;
            auto dlg = new TextAutoGenerateSamplingDialog(dialogParent);
            dlg->setAttribute(Qt::WA_DeleteOnClose);
            dlg->setServerName(info.serverName);
            dlg->setRequest(info.request);
            QObject::connect(dlg, &QDialog::finished, dlg, [answer](int result) {
                answer(result == QDialog::Accepted);
            });
            dlg->open();
        });
}
