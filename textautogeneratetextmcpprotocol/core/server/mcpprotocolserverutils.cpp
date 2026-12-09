/*
  SPDX-FileCopyrightText: 2026 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "mcpprotocolserverutils.h"
#include "common/mcpprotocolcommonutils.h"
#include "common/mcpprotocolkeychainutils.h"
#include "common/mcpprotocolsettings.h"
#include <KConfigGroup>
#include <KLocalizedString>
#include <KSharedConfig>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTextStream>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolTool>
#include <TextUtils/TextUtilsColorShell>
#include <algorithm>
#include <kconfig_version.h>

using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;

namespace
{
const char myLocalServerGroupName[] = "Local Server";
const char myHasAuthTokenKey[] = "HasAuthToken";
}

QByteArray McpProtocolServerUtils::generateAuthToken()
{
    return McpProtocolCommonUtils::generateAuthToken();
}

QByteArray McpProtocolServerUtils::authTokenIdentifier(const QString &configName)
{
    // Keep the historical identifier for the default server
    if (configName.isEmpty() || configName == McpProtocolCommonUtils::serverConfigFileName()) {
        return "mcp-server"_ba;
    }
    return "mcp-server-"_ba + configName.toUtf8();
}

void McpProtocolServerUtils::writeAuthToken(const QByteArray &token, const QString &configName)
{
    McpProtocolKeychainUtils::writeAuthToken(authTokenIdentifier(configName), token);
}

void McpProtocolServerUtils::readAuthToken(QObject *context, std::function<void(const QByteArray &)> callback, const QString &configName)
{
    McpProtocolKeychainUtils::readAuthToken(authTokenIdentifier(configName), context, std::move(callback));
}

void McpProtocolServerUtils::removeAuthToken(const QString &configName)
{
    McpProtocolKeychainUtils::removeAuthToken(authTokenIdentifier(configName));
}

QUrl McpProtocolServerUtils::defaultServerUrl()
{
    return QUrl(u"http://127.0.0.1:8765/mcp"_s);
}

void McpProtocolServerUtils::loadSettings(QObject *context, std::function<void(const McpProtocolSettings &)> callback)
{
    loadSettings(KSharedConfig::openConfig(McpProtocolCommonUtils::serverConfigFileName()), context, std::move(callback));
}

void McpProtocolServerUtils::loadSettings(const KSharedConfig::Ptr &config, QObject *context, std::function<void(const McpProtocolSettings &)> callback)
{
    const KConfigGroup group(config, QLatin1StringView(myLocalServerGroupName));
    McpProtocolSettings settings;
    settings.load(group);
    if (settings.serverUrl().isEmpty()) {
        settings.setServerUrl(defaultServerUrl());
    }
    if (!group.readEntry(myHasAuthTokenKey, false)) {
        callback(settings);
        return;
    }
    readAuthToken(
        context,
        [settings, callback = std::move(callback)](const QByteArray &token) mutable {
            settings.setAuthToken(token);
            callback(settings);
        },
        config->name());
}

void McpProtocolServerUtils::saveSettings(const KSharedConfig::Ptr &config, const McpProtocolSettings &settings)
{
    KConfigGroup group(config, QLatin1StringView(myLocalServerGroupName));
    const bool hadAuthToken = group.readEntry(myHasAuthTokenKey, false);
    group.deleteGroup();
    settings.save(group);
    const QByteArray token = settings.authToken();
    if (!token.isEmpty()) {
        group.writeEntry(myHasAuthTokenKey, true);
        writeAuthToken(token, config->name());
    } else if (hadAuthToken) {
        removeAuthToken(config->name());
    }
#if KCONFIG_VERSION >= QT_VERSION_CHECK(6, 33, 0)
    config->syncNow();
#else
    config->sync();
#endif
}

void McpProtocolServerUtils::saveSettings(const McpProtocolSettings &settings)
{
    saveSettings(KSharedConfig::openConfig(McpProtocolCommonUtils::serverConfigFileName()), settings);
}

namespace
{
void printToolsDefinitions(const QList<TextAutoGenerateTextMcpProtocolCore::McpProtocolTool> &lst, bool withArguments, const QString &toolName = {})
{
    struct ArgumentInfo {
        QString name;
        QString type;
        QString description;
        QString enumValues;
        QString defaultValue;
        bool required = false;
    };

    struct ToolInfo {
        QString groupName;
        QString groupTitle;
        QString toolName;
        QString description;
        QList<ArgumentInfo> arguments;
    };

    const auto jsonValueToString = [](const QJsonValue &value) -> QString {
        switch (value.type()) {
        case QJsonValue::String:
            return value.toString();
        case QJsonValue::Bool:
            return value.toBool() ? u"true"_s : u"false"_s;
        case QJsonValue::Double:
            return QString::number(value.toDouble());
        case QJsonValue::Array:
            return QString::fromUtf8(QJsonDocument(value.toArray()).toJson(QJsonDocument::Compact));
        case QJsonValue::Object:
            return QString::fromUtf8(QJsonDocument(value.toObject()).toJson(QJsonDocument::Compact));
        case QJsonValue::Null:
            return u"null"_s;
        case QJsonValue::Undefined:
            break;
        }
        return {};
    };

    QList<ToolInfo> toolInfoLst;
    toolInfoLst.reserve(lst.count());

    qsizetype nameWidth = 0;
    for (const auto &tool : lst) {
        if (!toolName.isEmpty() && toolName != tool.name()) {
            continue;
        }
        ToolInfo i;
        i.toolName = tool.name();
        i.description = tool.description().value_or(tool.title().value_or(QString()));

        nameWidth = std::max(nameWidth, i.toolName.size());

        if (withArguments) {
            const auto inputSchema = tool.inputSchema();
            const QStringList required = inputSchema.required().value_or(QStringList());
            if (const auto &properties = inputSchema.properties(); properties.has_value()) {
                for (const auto &[argName, argObj] : properties->asKeyValueRange()) {
                    ArgumentInfo arg;
                    arg.name = argName;
                    arg.required = required.contains(argName);
                    const QJsonValue typeValue = argObj.value("type"_L1);
                    if (typeValue.isArray()) {
                        QStringList types;
                        const QJsonArray typeArray = typeValue.toArray();
                        for (const auto &t : typeArray) {
                            types.append(t.toString());
                        }
                        arg.type = types.join(u'|');
                    } else {
                        arg.type = typeValue.toString();
                    }
                    if (arg.type == "array"_L1) {
                        if (const QString itemsType = argObj.value("items"_L1).toObject().value("type"_L1).toString(); !itemsType.isEmpty()) {
                            arg.type = u"array<%1>"_s.arg(itemsType);
                        }
                    }
                    arg.description = argObj.value("description"_L1).toString();
                    if (arg.description.isEmpty()) {
                        arg.description = argObj.value("title"_L1).toString();
                    }
                    if (const QJsonValue enumValue = argObj.value("enum"_L1); enumValue.isArray()) {
                        QStringList values;
                        const QJsonArray enumArray = enumValue.toArray();
                        for (const auto &v : enumArray) {
                            values.append(jsonValueToString(v));
                        }
                        arg.enumValues = values.join(", "_L1);
                    }
                    if (argObj.contains("default"_L1)) {
                        arg.defaultValue = jsonValueToString(argObj.value("default"_L1));
                    }
                    i.arguments.append(std::move(arg));
                }
            }
            // Required arguments first
            std::stable_sort(i.arguments.begin(), i.arguments.end(), [](const ArgumentInfo &left, const ArgumentInfo &right) {
                return left.required && !right.required;
            });
        }

        if (const auto meta = tool.meta(); meta.has_value() && meta->meta().has_value()) {
            const auto values = *meta->meta();
            i.groupName = values.value(McpProtocolCommonUtils::metaGroupName()).toString();
            i.groupTitle = values.value(McpProtocolCommonUtils::metaGroupTitle()).toString();
        }
        toolInfoLst.append(std::move(i));
    }

    // Tools without group first, then tools grouped by _meta group
    std::sort(toolInfoLst.begin(), toolInfoLst.end(), [](const ToolInfo &left, const ToolInfo &right) {
        return std::tie(left.groupName, left.toolName) < std::tie(right.groupName, right.toolName);
    });

    QTextStream out(stdout);
    if (!toolName.isEmpty() && toolInfoLst.isEmpty()) {
        out << TextUtils::TextUtilsColorShell::red(i18n("Tool \"%1\" not found.", toolName)) << '\n';
        return;
    }
    if (toolName.isEmpty()) {
        out << TextUtils::TextUtilsColorShell::bold(i18n("List of Tools:")) << '\n';
    }

    QString currentGroupName;
    const QString tab = u"  "_s;
    for (const auto &tool : toolInfoLst) {
        QString firstIndent = toolName.isEmpty() ? tab : QString();
        if (toolName.isEmpty()) {
            if (tool.groupName != currentGroupName) {
                currentGroupName = tool.groupName;
                out << tab << TextUtils::TextUtilsColorShell::cyan(tool.groupTitle.isEmpty() ? tool.groupName : tool.groupTitle) << '\n';
            }
        }
        firstIndent = toolName.isEmpty() ? tab + firstIndent : firstIndent;
        out << firstIndent << TextUtils::TextUtilsColorShell::bold(tool.toolName.leftJustified(nameWidth)) << "   " << tool.description << '\n';
        if (withArguments) {
            if (tool.arguments.isEmpty()) {
                out << firstIndent << tab << TextUtils::TextUtilsColorShell::dim(i18n("No arguments")) << '\n' << '\n';
                continue;
            }
            qsizetype argNameWidth = 0;
            for (const auto &arg : tool.arguments) {
                argNameWidth = std::max(argNameWidth, arg.name.size());
            }
            for (const auto &arg : tool.arguments) {
                out << firstIndent << tab << TextUtils::TextUtilsColorShell::underline(arg.name) << QString(argNameWidth - arg.name.size(), u' ');
                if (!arg.type.isEmpty()) {
                    out << tab << TextUtils::TextUtilsColorShell::cyan(arg.type);
                }
                out << tab
                    << (arg.required ? TextUtils::TextUtilsColorShell::red(i18n("(required)")) : TextUtils::TextUtilsColorShell::dim(i18n("(optional)")));
                if (!arg.description.isEmpty()) {
                    out << tab << arg.description;
                }
                if (!arg.enumValues.isEmpty()) {
                    out << tab << TextUtils::TextUtilsColorShell::dim(i18n("[values: %1]", arg.enumValues));
                }
                if (!arg.defaultValue.isEmpty()) {
                    out << tab << TextUtils::TextUtilsColorShell::dim(i18n("[default: %1]", arg.defaultValue));
                }
                out << '\n';
            }
            out << '\n';
        }
    }
}
}

void McpProtocolServerUtils::printToolsWithArguments(const QList<TextAutoGenerateTextMcpProtocolCore::McpProtocolTool> &lst)
{
    printToolsDefinitions(lst, true);
}

void McpProtocolServerUtils::printTools(const QList<TextAutoGenerateTextMcpProtocolCore::McpProtocolTool> &lst)
{
    printToolsDefinitions(lst, false);
}

void McpProtocolServerUtils::printToolWithArguments(const QList<TextAutoGenerateTextMcpProtocolCore::McpProtocolTool> &lst, const QString &toolName)
{
    printToolsDefinitions(lst, true, toolName);
}
