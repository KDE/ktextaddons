/*
  SPDX-FileCopyrightText: 2026 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "textautogeneratetoolpluginconfirmationhandler.h"
#include "core/tools/textautogeneratetexttoolpluginconfirmation.h"
#include <KLocalizedString>
#include <KMessageBox>
#include <QPointer>
#include <QWidget>

using namespace TextAutoGenerateText;
using namespace Qt::Literals::StringLiterals;

void TextAutoGenerateToolPluginConfirmationHandler::installConfirmationHandler(TextAutoGenerateTextToolPluginConfirmation *confirmation, QWidget *parent)
{
    const QPointer<QWidget> parentWidget(parent);
    confirmation->setConfirmationHandler([parentWidget](const TextAutoGenerateTextToolPluginConfirmation::ToolConfirmationInfo &info,
                                                        const std::function<void(TextAutoGenerateTextToolPluginConfirmation::ToolConfirmation)> &answer) {
        QStringList arguments;
        arguments.reserve(info.arguments.count());
        for (const auto &argument : info.arguments) {
            arguments.append(u"%1: %2"_s.arg(argument.keyTool, argument.value));
        }
        const QString details = info.description + u"\n\n"_s + i18n("Arguments:\n%1", arguments.join(u'\n'));
        const KGuiItem allowItem(i18nc("@action:button", "Allow"), u"dialog-ok"_s);
        const KGuiItem denyItem(i18nc("@action:button", "Deny"), u"dialog-cancel"_s);
        const auto options = KMessageBox::Notify | KMessageBox::PlainText;
        if (info.risk == TextAutoGenerateTextToolPlugin::TextToolRisk::Execute) {
            // A command must be accepted each time: it's not possible to always allow it
            const QString text = i18n("The tool \"%1\" wants to run a command on your computer.", info.displayName);
            const auto result = KMessageBox::warningTwoActions(parentWidget,
                                                               text + u"\n\n"_s + details,
                                                               i18nc("@title:window", "Run Command"),
                                                               allowItem,
                                                               denyItem,
                                                               QString(),
                                                               options | KMessageBox::Dangerous);
            answer(result == KMessageBox::PrimaryAction ? TextAutoGenerateTextToolPluginConfirmation::ToolConfirmation::Allow
                                                        : TextAutoGenerateTextToolPluginConfirmation::ToolConfirmation::Deny);
            return;
        }
        const QString text = i18n("The tool \"%1\" wants to modify data on your computer.", info.displayName);
        const auto result = KMessageBox::questionTwoActionsCancel(parentWidget,
                                                                  text + u"\n\n"_s + details,
                                                                  i18nc("@title:window", "Run Tool"),
                                                                  allowItem,
                                                                  KGuiItem(i18nc("@action:button", "Always Allow This Tool"), u"security-medium"_s),
                                                                  denyItem,
                                                                  QString(),
                                                                  options);
        switch (result) {
        case KMessageBox::PrimaryAction:
            answer(TextAutoGenerateTextToolPluginConfirmation::ToolConfirmation::Allow);
            break;
        case KMessageBox::SecondaryAction:
            answer(TextAutoGenerateTextToolPluginConfirmation::ToolConfirmation::AlwaysAllowTool);
            break;
        default:
            answer(TextAutoGenerateTextToolPluginConfirmation::ToolConfirmation::Deny);
            break;
        }
    });
}
