/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include "textautogeneratetextcore_export.h"
#include <QByteArray>
#include <QList>
#include <QString>
#include <TextAutoGenerateText/TextAutoGenerateReply>
#include <TextAutoGenerateText/TextAutoGenerateTextToolPlugin>
#include <functional>

class QObject;
namespace TextAutoGenerateText
{
/*!
 * \class TextAutoGenerateText::TextAutoGenerateTextToolPluginConfirmation
 * \brief Asks user before running a tool plugin which modifies data or runs commands.
 * \inmodule TextAutoGenerateText
 */
class TEXTAUTOGENERATETEXTCORE_EXPORT TextAutoGenerateTextToolPluginConfirmation
{
public:
    enum class ToolConfirmation : uint8_t {
        Deny,
        Allow,
        // Allow and don't ask anymore for this tool (ignored for tools which run commands)
        AlwaysAllowTool,
    };

    struct ToolConfirmationInfo {
        QByteArray toolNameId;
        QString displayName;
        QString description;
        TextAutoGenerateTextToolPlugin::TextToolRisk risk = TextAutoGenerateTextToolPlugin::TextToolRisk::ReadOnly;
        QList<TextAutoGenerateReply::ToolCallArgument> arguments;
        // Chat whose answer calls tool, empty when it's unknown
        QByteArray chatId;
        QString confirmationDetails;
    };

    /*!
     * Asks user to confirm tool call, \a answer must be called with user choice.
     */
    using ConfirmationHandler = std::function<void(const ToolConfirmationInfo &info, const std::function<void(ToolConfirmation)> &answer)>;

    TextAutoGenerateTextToolPluginConfirmation();
    ~TextAutoGenerateTextToolPluginConfirmation();

    /*!
     * Handler used to ask user before calling a tool. Without handler tools are called without confirmation.
     */
    void setConfirmationHandler(const ConfirmationHandler &handler);

    /*!
     * Config file used to store tools always allowed, default config of application when empty.
     */
    void setConfigFileName(const QString &configFileName);

    [[nodiscard]] bool needConfirmation(const TextAutoGenerateTextToolPlugin *plugin) const;

    /*!
     * Calls \a callback with true when user accepts to run tool of \a plugin.
     * \a callback is not called when \a context was destroyed before user answered.
     */
    void confirmToolCall(const QByteArray &chatId,
                         const TextAutoGenerateTextToolPlugin *plugin,
                         const QList<TextAutoGenerateReply::ToolCallArgument> &arguments,
                         QObject *context,
                         const std::function<void(bool)> &callback);

    [[nodiscard]] bool isToolAlwaysAllowed(const QByteArray &toolNameId) const;
    void setToolAlwaysAllowed(const QByteArray &toolNameId, bool allowed);
    [[nodiscard]] QList<QByteArray> alwaysAllowedTools() const;
    void setAlwaysAllowedTools(const QList<QByteArray> &tools);

private:
    ConfirmationHandler mConfirmationHandler;
    QString mConfigFileName;
};
}
