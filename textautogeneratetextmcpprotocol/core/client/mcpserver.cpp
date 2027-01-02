/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "mcpserver.h"
#include "common/mcpprotocolcommonutils.h"
#include "textautogeneratetextmcpprotocol_core_debug.h"
#include <KConfigGroup>
#include <KLocalizedString>

using namespace TextAutoGenerateTextMcpProtocolCore;
using namespace Qt::Literals::StringLiterals;
McpServer::McpServer() = default;

McpServer::~McpServer() = default;

bool McpServer::operator==(const McpServer &other) const
{
    return mEnabled == other.mEnabled && mName == other.mName && mIconName == other.mIconName && mIdentifier == other.mIdentifier
        && mTransportType == other.mTransportType && mSettings == other.mSettings && mFilterTools == other.mFilterTools && mAllowedTools == other.mAllowedTools
        && mConfigModule == other.mConfigModule;
}

void McpServer::createUniqueIdentifier()
{
    mIdentifier = McpProtocolCommonUtils::generateUUid();
}

bool McpServer::enabled() const
{
    return mEnabled;
}

void McpServer::setEnabled(bool newEnabled)
{
    mEnabled = newEnabled;
}

QString McpServer::name() const
{
    return mName;
}

void McpServer::setName(const QString &newName)
{
    mName = newName;
}

QByteArray McpServer::identifier() const
{
    return mIdentifier;
}

void McpServer::setIdentifier(const QByteArray &newIdentifier)
{
    mIdentifier = newIdentifier;
}

void McpServer::load(const KConfigGroup &config)
{
    mEnabled = config.readEntry("Enabled", true);
    mName = config.readEntry("Name", QString());
    setIconName(config.readEntry("IconName", QString()));
    mIdentifier = config.readEntry("Id", QByteArray());
    mTransportType = convertTransportTypeFromString(config.readEntry("TransportType", QString()));
    mFilterTools = config.readEntry("FilterTools", false);
    mAllowedTools = config.readEntry("AllowedTools", QStringList());
    mConfigModule = config.readEntry("ConfigModule", QString());
    mSettings.load(config);
}

void McpServer::save(KConfigGroup &config) const
{
    config.writeEntry(u"Id"_s, mIdentifier);
    config.writeEntry(u"Name"_s, mName);
    config.writeEntry(u"Enabled"_s, mEnabled);
    config.writeEntry(u"TransportType"_s, convertTransportTypeToString(mTransportType));
    config.writeEntry(u"IconName"_s, mIconName);
    config.writeEntry(u"FilterTools"_s, mFilterTools);
    config.writeEntry(u"AllowedTools"_s, mAllowedTools);
    config.writeEntry(u"ConfigModule"_s, mConfigModule);
    mSettings.save(config);
}

bool McpServer::isValid() const
{
    if (mTransportType == TextAutoGenerateTextMcpProtocolCore::McpProtocolPlugin::TransportType::Unknown) {
        return false;
    }
    if (mTransportType == TextAutoGenerateTextMcpProtocolCore::McpProtocolPlugin::TransportType::Stdio) {
        if (!mSettings.hasValidCommand()) {
            return false;
        }
    } else {
        if (!mSettings.hasValidServerUrl()) {
            return false;
        }
    }
    return !mIdentifier.isEmpty() && !mName.isEmpty();
}

TextAutoGenerateTextMcpProtocolCore::McpProtocolPlugin::TransportType McpServer::transportType() const
{
    return mTransportType;
}

void McpServer::setTransportType(TextAutoGenerateTextMcpProtocolCore::McpProtocolPlugin::TransportType newServerType)
{
    mTransportType = newServerType;
}

QString McpServer::transportTypeI18n(TextAutoGenerateTextMcpProtocolCore::McpProtocolPlugin::TransportType type)
{
    switch (type) {
    case TextAutoGenerateTextMcpProtocolCore::McpProtocolPlugin::TransportType::Sse:
        return i18nc("@item:inlistbox", "SSE");
    case TextAutoGenerateTextMcpProtocolCore::McpProtocolPlugin::TransportType::Stdio:
        return i18nc("@item:inlistbox", "Standard IO");
    case TextAutoGenerateTextMcpProtocolCore::McpProtocolPlugin::TransportType::StreamableHttp:
        return i18nc("@item:inlistbox", "Streamable HTTP");
    case TextAutoGenerateTextMcpProtocolCore::McpProtocolPlugin::TransportType::Unknown:
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Type not defined. It's a bug";
        return {};
    }
    return {};
}

McpProtocolSettings McpServer::settings() const
{
    return mSettings;
}

void McpServer::setSettings(TextAutoGenerateTextMcpProtocolCore::McpProtocolSettings newSettings)
{
    mSettings = std::move(newSettings);
}

QString McpServer::iconName() const
{
    return mIconName;
}

void McpServer::setIconName(const QString &newIconName)
{
    if (mIconName != newIconName) {
        mIconName = newIconName;
        mIcon = QIcon::fromTheme(mIconName);
    }
}

QIcon McpServer::icon() const
{
    return mIcon;
}

bool McpServer::filterTools() const
{
    return mFilterTools;
}

void McpServer::setFilterTools(bool newFilterTools)
{
    mFilterTools = newFilterTools;
}

QStringList McpServer::allowedTools() const
{
    return mAllowedTools;
}

void McpServer::setAllowedTools(const QStringList &newAllowedTools)
{
    mAllowedTools = newAllowedTools;
}

bool McpServer::isToolAllowed(const QString &toolName) const
{
    return !mFilterTools || mAllowedTools.contains(toolName);
}

QString McpServer::configModule() const
{
    return mConfigModule;
}

void McpServer::setConfigModule(const QString &newConfigModule)
{
    mConfigModule = newConfigModule;
}

QString McpServer::convertTransportTypeToString(TextAutoGenerateTextMcpProtocolCore::McpProtocolPlugin::TransportType type)
{
    switch (type) {
    case TextAutoGenerateTextMcpProtocolCore::McpProtocolPlugin::TransportType::Sse:
        return u"sse"_s;
    case TextAutoGenerateTextMcpProtocolCore::McpProtocolPlugin::TransportType::Stdio:
        return u"stdio"_s;
    case TextAutoGenerateTextMcpProtocolCore::McpProtocolPlugin::TransportType::StreamableHttp:
        return u"streamablehttp"_s;
    case TextAutoGenerateTextMcpProtocolCore::McpProtocolPlugin::TransportType::Unknown:
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Type not defined. It's a bug";
        return {};
    }
    return {};
}

TextAutoGenerateTextMcpProtocolCore::McpProtocolPlugin::TransportType McpServer::convertTransportTypeFromString(const QString &str)
{
    if (str == "sse"_L1) {
        return TextAutoGenerateTextMcpProtocolCore::McpProtocolPlugin::TransportType::Sse;
    } else if (str == "stdio"_L1) {
        return TextAutoGenerateTextMcpProtocolCore::McpProtocolPlugin::TransportType::Stdio;
    } else if (str == "streamablehttp"_L1) {
        return TextAutoGenerateTextMcpProtocolCore::McpProtocolPlugin::TransportType::StreamableHttp;
    } else {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Type not defined. It's a bug" << str;
        return TextAutoGenerateTextMcpProtocolCore::McpProtocolPlugin::TransportType::Unknown;
    }
}

QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpServer &t)
{
    d.space() << "enabled:" << t.enabled();
    d.space() << "name:" << t.name();
    d.space() << "iconName:" << t.iconName();
    d.space() << "identifier:" << t.identifier();
    d.space() << "serverType:" << t.transportType();
    d.space() << "settings:" << t.settings();
    d.space() << "filterTools:" << t.filterTools();
    d.space() << "allowedTools:" << t.allowedTools();
    d.space() << "configModule:" << t.configModule();
    return d;
}
