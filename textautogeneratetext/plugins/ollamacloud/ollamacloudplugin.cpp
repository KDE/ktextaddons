/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "ollamacloudplugin.h"
#include "autogeneratetext_ollamacloud_plugin_debug.h"
#include "core/textautogeneratemanager.h"
#include "core/textautogeneratetextinstancesmanager.h"
#include "core/textautogeneratetextutils.h"
#include "ollamacloudconfiguredialog.h"
#include "ollamacloudmanager.h"
#include "ollamacloudsettings.h"
#include "ollamacommonmodelutils.h"
#include "ollamacommonreply.h"
#include "plugincommonsaveloadpassword.h"
#include "textautogeneratetextrequest.h"
#include <KLocalizedString>
using namespace Qt::Literals::StringLiterals;
OllamaCloudPlugin::OllamaCloudPlugin(TextAutoGenerateText::TextAutoGenerateManager *manager,
                                     TextAutoGenerateText::TextAutoGenerateTextInstance *instance,
                                     QObject *parent)
    : TextAutoGenerateText::TextAutoGenerateTextPlugin{manager, instance, parent}
    , mOllamaCloudSettings(std::make_unique<OllamaCloudSettings>())
    , mOllamaCloudManager(new OllamaCloudManager(mOllamaCloudSettings.get(), this))
{
    connect(this, &OllamaCloudPlugin::loadApiKeyDone, this, [this]() {
        if (this->manager()->textAutoGenerateTextInstancesManager()->isCurrentInstance(instanceUuid())) {
            mOllamaCloudManager->loadModels();
        }
    });
    connect(mOllamaCloudManager, &OllamaCloudManager::errorOccurred, this, &OllamaCloudPlugin::errorOccurred);
    connect(mOllamaCloudManager, &OllamaCloudManager::modelsLoadDone, this, [this](const OllamaCloudManager::ModelsInfo &modelinfo) {
        if (modelinfo.hasError) {
            setReady(false);
            Q_EMIT downloadErrorOccurred(modelinfo.errorOccured);
            mModels.clear();
        } else {
            mModels = modelinfo.models;
            const QList<OllamaCommonModelAvailableInfo> displayAvailablesModels = OllamaCommonModelUtils::extractAvailableModel(modelinfo);
            mOllamaCloudManager->setAvailableInfos(displayAvailablesModels);
            setReady(true);
        }
    });
}

OllamaCloudPlugin::~OllamaCloudPlugin() = default;

void OllamaCloudPlugin::load(const KConfigGroup &config)
{
    mOllamaCloudSettings->load(config);
    loadApiKey();
}

QString OllamaCloudPlugin::passwordServiceName() const
{
    return u"OllamaCloudPluginAutoGenerateText"_s;
}

void OllamaCloudPlugin::save(KConfigGroup &config)
{
    mOllamaCloudSettings->save(config);
    auto saveLoadJob = new PluginCommonSaveLoadPassword(this);
    saveLoadJob->writePassword(passwordServiceName(), instanceUuid(), mOllamaCloudManager->apiKey());
}

void OllamaCloudPlugin::removeApiKey()
{
    auto saveLoadJob = new PluginCommonSaveLoadPassword(this);
    saveLoadJob->removeApiKey(passwordServiceName(), instanceUuid());
}

void OllamaCloudPlugin::loadApiKey()
{
    auto saveLoadJob = new PluginCommonSaveLoadPassword(this);
    connect(saveLoadJob, &PluginCommonSaveLoadPassword::loadApiKeyDone, this, [this](const QString &data) {
        mOllamaCloudManager->setApiKey(data);
        Q_EMIT loadApiKeyDone();
    });
    saveLoadJob->loadApiKey(passwordServiceName(), instanceUuid());
}

TextAutoGenerateText::TextAutoGenerateTextPlugin::EngineType OllamaCloudPlugin::engineType() const
{
    return TextAutoGenerateText::TextAutoGenerateTextPlugin::EngineType::Network;
}

QString OllamaCloudPlugin::translatedPluginName() const
{
    return i18n("Ollama Cloud");
}

void OllamaCloudPlugin::showConfigureDialog(QWidget *parentWidget)
{
    OllamaCloudConfigureDialog d(mOllamaCloudManager, parentWidget);
    if (d.exec()) {
        Q_EMIT configChanged();
    }
}

QString OllamaCloudPlugin::engineName() const
{
    return "ollamacloud"_L1;
}

void OllamaCloudPlugin::askToAssistant(const QString &msg)
{
    TextAutoGenerateText::TextAutoGenerateTextRequest req;
    req.setMessage(msg);
    req.setModel(currentModel());
    auto reply = mOllamaCloudManager->getCompletion(req);
    if (!reply) {
        return;
    }
    const QByteArray uuid = TextAutoGenerateText::TextAutoGenerateTextUtils::generateUUid();
    mConnections.insert(
        reply,
        std::pair<QByteArray, QMetaObject::Connection>(uuid, connect(reply, &TextAutoGenerateText::TextAutoGenerateReply::contentAdded, this, [reply, this]() {
                                                           Q_EMIT askToAssistantAnswer(reply->readResponse());
                                                       })));
    mConnections.insert(
        reply,
        std::pair<QByteArray, QMetaObject::Connection>(uuid, connect(reply, &TextAutoGenerateText::TextAutoGenerateReply::finished, this, [reply, this] {
                                                           Q_EMIT askToAssistantDone();
                                                           mConnections.remove(reply);
                                                           reply->deleteLater();
                                                       })));
}

TextAutoGenerateText::TextAutoGenerateReply *OllamaCloudPlugin::chatCompletion(const TextAutoGenerateText::TextAutoGenerateTextRequest &request)
{
    return mOllamaCloudManager->getChatCompletion(request);
}

void OllamaCloudPlugin::sendToAssistant(const SendToAssistantInfo &info)
{
    const TextAutoGenerateText::TextAutoGenerateTextRequest req = convertSendToAssistantInfoToTextRequest(info);
    auto reply = mOllamaCloudManager->getChatCompletion(req);
    if (!reply) {
        return;
    }
    const QByteArray messageUuid = info.messageUuid;
    const QByteArray chatId = info.chatId;
    mConnections.insert(
        reply,
        std::pair<QByteArray, QMetaObject::Connection>(messageUuid,
                                                       connect(reply, &OllamaCommonReply::contentAdded, this, [reply, messageUuid, chatId, this]() {
                                                           manager()->replaceContent(chatId, messageUuid, reply->readResponse(), {}); // TODO
                                                       })));
    mConnections.insert(
        reply,
        std::pair<QByteArray, QMetaObject::Connection>(messageUuid,
                                                       connect(reply, &OllamaCommonReply::finished, this, [reply, messageUuid, chatId, info, this] {
                                                           if (const auto response = reply->readResponse(); response.hasToolCallArguments()) {
                                                               processToolCalls(info, response);
                                                           } else {
                                                               manager()->changeInProgress(chatId, messageUuid, false);
                                                           }
                                                           qCDebug(AUTOGENERATETEXT_OLLAMACLOUD_PLUGIN_LOG) << " progress finished";
                                                           mConnections.remove(reply);
                                                           reply->deleteLater();
                                                       })));
}

QString OllamaCloudPlugin::displayName() const
{
    return mOllamaCloudSettings->displayName();
}

void OllamaCloudPlugin::setDisplayName(const QString &newName)
{
    mOllamaCloudSettings->setDisplayName(newName);
}

QString OllamaCloudPlugin::currentModel() const
{
    if (mOllamaCloudSettings->currentModel().isEmpty()) {
        return fallBackModel();
    }
    return mOllamaCloudSettings->currentModel();
}

void OllamaCloudPlugin::setCurrentModel(const QString &m)
{
    mOllamaCloudSettings->setCurrentModel(m);
    Q_EMIT configChanged();
    Q_EMIT currentModelChanged();
}

bool OllamaCloudPlugin::hasVisionSupport() const
{
    return false;
}

bool OllamaCloudPlugin::hasToolsSupport() const
{
    return false;
}

TextAutoGenerateText::TextAutoGenerateMessage::ToolCallFormat OllamaCloudPlugin::toolCallFormat() const
{
    return TextAutoGenerateText::TextAutoGenerateMessage::ToolCallFormat::Ollama;
}

bool OllamaCloudPlugin::hasOcrSupport() const
{
    return false;
}

bool OllamaCloudPlugin::hasAudioSupport() const
{
    return false;
}

bool OllamaCloudPlugin::hasThinkSupport() const
{
    return mOllamaCloudSettings->thoughtProcessing() && mOllamaCloudManager->hasThinkSupport(currentModel());
}

void OllamaCloudPlugin::remove()
{
    removeApiKey();
}

QString OllamaCloudPlugin::shareNamePrompt() const
{
    return OllamaCommonModelUtils::generateUserPrompt(mOllamaCloudSettings->shareNameType());
}

#include "moc_ollamacloudplugin.cpp"
