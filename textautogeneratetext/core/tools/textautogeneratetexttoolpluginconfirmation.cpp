/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "textautogeneratetexttoolpluginconfirmation.h"
#include <KConfigGroup>
#include <KSharedConfig>
#include <QObject>
#include <QPointer>
#include <kconfig_version.h>

using namespace TextAutoGenerateText;
using namespace Qt::Literals::StringLiterals;

namespace
{
constexpr auto confirmationGroupName = "ToolPluginConfirmation"_L1;
constexpr auto alwaysAllowedToolsKey = "AlwaysAllowedTools";
}

TextAutoGenerateTextToolPluginConfirmation::TextAutoGenerateTextToolPluginConfirmation() = default;

TextAutoGenerateTextToolPluginConfirmation::~TextAutoGenerateTextToolPluginConfirmation() = default;

void TextAutoGenerateTextToolPluginConfirmation::setConfirmationHandler(const ConfirmationHandler &handler)
{
    mConfirmationHandler = handler;
}

void TextAutoGenerateTextToolPluginConfirmation::setConfigFileName(const QString &configFileName)
{
    mConfigFileName = configFileName;
}

bool TextAutoGenerateTextToolPluginConfirmation::needConfirmation(const TextAutoGenerateTextToolPlugin *plugin) const
{
    if (!mConfirmationHandler || !plugin) {
        return false;
    }
    switch (plugin->risk()) {
    case TextAutoGenerateTextToolPlugin::TextToolRisk::ReadOnly:
        return false;
    case TextAutoGenerateTextToolPlugin::TextToolRisk::Write:
        return !isToolAlwaysAllowed(plugin->toolNameId());
    case TextAutoGenerateTextToolPlugin::TextToolRisk::Execute:
        // Each command must be accepted
        return true;
    }
    return true;
}

void TextAutoGenerateTextToolPluginConfirmation::confirmToolCall(const QByteArray &chatId,
                                                                 const TextAutoGenerateTextToolPlugin *plugin,
                                                                 const QList<TextAutoGenerateReply::ToolCallArgument> &arguments,
                                                                 QObject *context,
                                                                 const std::function<void(bool)> &callback)
{
    if (!needConfirmation(plugin)) {
        callback(true);
        return;
    }
    const ToolConfirmationInfo info{
        .toolNameId = plugin->toolNameId(),
        .displayName = plugin->displayName(),
        .description = plugin->description(),
        .risk = plugin->risk(),
        .arguments = arguments,
        .chatId = chatId,
        .confirmationDetails = plugin->confirmationDetails(arguments),
    };
    const QPointer<QObject> guard(context);
    mConfirmationHandler(info, [this, guard, callback, toolNameId = info.toolNameId, risk = info.risk](ToolConfirmation confirmation) {
        if (confirmation == ToolConfirmation::AlwaysAllowTool && risk != TextAutoGenerateTextToolPlugin::TextToolRisk::Execute) {
            setToolAlwaysAllowed(toolNameId, true);
        }
        if (guard) {
            callback(confirmation != ToolConfirmation::Deny);
        }
    });
}

bool TextAutoGenerateTextToolPluginConfirmation::isToolAlwaysAllowed(const QByteArray &toolNameId) const
{
    return alwaysAllowedTools().contains(toolNameId);
}

void TextAutoGenerateTextToolPluginConfirmation::setToolAlwaysAllowed(const QByteArray &toolNameId, bool allowed)
{
    QList<QByteArray> tools = alwaysAllowedTools();
    tools.removeAll(toolNameId);
    if (allowed) {
        tools.append(toolNameId);
    }
    setAlwaysAllowedTools(tools);
}

QList<QByteArray> TextAutoGenerateTextToolPluginConfirmation::alwaysAllowedTools() const
{
    const KConfigGroup group(KSharedConfig::openConfig(mConfigFileName), confirmationGroupName);
    return group.readEntry(alwaysAllowedToolsKey, QList<QByteArray>());
}

void TextAutoGenerateTextToolPluginConfirmation::setAlwaysAllowedTools(const QList<QByteArray> &tools)
{
    KConfigGroup group(KSharedConfig::openConfig(mConfigFileName), confirmationGroupName);
    group.writeEntry(alwaysAllowedToolsKey, tools);
#if KCONFIG_VERSION >= QT_VERSION_CHECK(6, 33, 0)
    group.syncNow();
#else
    group.sync();
#endif
}
