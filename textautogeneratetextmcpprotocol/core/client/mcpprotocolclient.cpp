/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "mcpprotocolclient.h"
#include "common/mcpprotocolplugininterface.h"
#include "textautogeneratetextmcpprotocol_core_debug.h"
#include <KPluginFactory>
#include <KPluginMetaData>

using namespace TextAutoGenerateTextMcpProtocolCore;
using namespace Qt::Literals::StringLiterals;
McpProtocolClient::McpProtocolClient(McpProtocolPlugin::TransportType protocolType, QObject *parent)
    : QObject{parent}
    , mProtocolType(protocolType)
{
    loadPlugin();
}

McpProtocolClient::~McpProtocolClient() = default;

void McpProtocolClient::loadPlugin()
{
    const KPluginMetaData serverPlugin(u"kf6/textautogeneratetext/mcpprotocol/autogeneratetext_mcpprotocolclientplugin"_s);
    if (const auto result = KPluginFactory::instantiatePlugin<TextAutoGenerateTextMcpProtocolCore::McpProtocolPlugin>(serverPlugin, this); result) {
        mPlugin = result.plugin;
        initialize();
    } else {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Impossible to find  autogeneratetext_mcpprotocolclientplugin plugin";
    }
}

void McpProtocolClient::initialize()
{
    if (mPlugin) {
        mPluginInterface = mPlugin->createInterface(mProtocolType, this);
        if (mPluginInterface) {
            connect(mPluginInterface, &McpProtocolPluginInterface::error, this, &McpProtocolClient::error);
            connect(mPluginInterface, &McpProtocolPluginInterface::received, this, &McpProtocolClient::received);
            connect(mPluginInterface, &McpProtocolPluginInterface::started, this, &McpProtocolClient::started);
            connect(mPluginInterface, &McpProtocolPluginInterface::finished, this, &McpProtocolClient::finished);
        }
    } else {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "plugin not found for " << mProtocolType;
    }
}

void McpProtocolClient::setSettings(const McpProtocolSettings &settings)
{
    if (mPluginInterface) {
        mPluginInterface->setSettings(settings);
    } else {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "mPluginInterface is nullptr. It's a bug";
    }
}

bool McpProtocolClient::canStart() const
{
    if (mPluginInterface) {
        const bool result = mPluginInterface->canStart();
        if (!result) {
            qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Impossible to start client. Missing McpProtocolSettings. It's a bug";
        }
        return result;
    }
    qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Impossible to start client. mPluginInterface is null. It's a bug";
    return false;
}

void McpProtocolClient::notify(const QJsonObject &obj)
{
    emitNotificationOrRequest(obj);
}

void McpProtocolClient::request(const QJsonObject &obj)
{
    emitNotificationOrRequest(obj);
}

void McpProtocolClient::respond(const QJsonObject &obj)
{
    emitNotificationOrRequest(obj);
}

bool McpProtocolClient::cancelRequest(const QJsonValue &id)
{
    return mPluginInterface && mPluginInterface->cancelRequest(id);
}

void McpProtocolClient::emitNotificationOrRequest(const QJsonObject &obj)
{
    if (mPluginInterface) {
        mPluginInterface->send(obj);
    }
}

void McpProtocolClient::start()
{
    if (canStart()) {
        mPluginInterface->start();
    }
}

void McpProtocolClient::stop()
{
    if (mPluginInterface) {
        mPluginInterface->stop();
    }
}

McpProtocolPlugin::TransportType McpProtocolClient::protocolType() const
{
    return mProtocolType;
}

#include "moc_mcpprotocolclient.cpp"
