/*
  SPDX-FileCopyrightText: 2025-2026 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "genericnetworkmanager.h"
#include "autogeneratetext_genericnetwork_debug.h"
#include "core/textautogenerateengineaccessmanager.h"
#include "core/textautogeneratetextrequest.h"
#include "genericnetworkreply.h"
#include "genericnetworkserverinfo.h"
#include "genericnetworksettings.h"
#include "modelsmanager/genericnetworkmodelavailableinfos.h"
#include <KLocalizedString>
#include <QJsonDocument>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <TextAutoGenerateText/TextAutoGenerateTextToolPluginManager>

using namespace Qt::Literals::StringLiterals;
GenericNetworkManager::GenericNetworkManager(GenericNetworkSettings *settings, QObject *parent)
    : TextAutoGenerateText::TextAutoGenerateManagerBase{parent}
    , mGenericNetworkSettings(settings)
{
}

GenericNetworkManager::~GenericNetworkManager()
{
}

void GenericNetworkManager::loadModels()
{
    if (mCheckConnect) {
        disconnect(mCheckConnect);
    }
    qDebug() << " apiUrl() ********* " << apiUrl();
    QNetworkRequest req{QUrl::fromUserInput(apiUrl() + u"models"_s)};
    req.setHeader(QNetworkRequest::ContentTypeHeader, u"application/json"_s);
    if (mApiKey.isEmpty()) {
        qCWarning(AUTOGENERATETEXT_GENERICNETWORK_LOG) << "Api key is missing";
    } else {
        req.setRawHeader("Authorization"_ba, "Bearer "_ba + mApiKey.toLatin1());
    }
    auto rep = TextAutoGenerateText::TextAutoGenerateEngineAccessManager::self()->networkManager()->get(req);
    // The caller owns a reply returned by QNetworkAccessManager. This connection is kept out of
    // mCheckConnect on purpose: a later call disconnects that one, and the reply still in flight
    // must be disposed of when it finishes.
    connect(rep, &QNetworkReply::finished, rep, &QNetworkReply::deleteLater);
    mCheckConnect = connect(rep, &QNetworkReply::finished, this, [this, rep] {
        if (rep->error() != QNetworkReply::NoError) {
            // Some servers don't implement the "models" endpoint
            const bool noModelsEndpoint = rep->error() == QNetworkReply::ContentNotFoundError
                || rep->error() == QNetworkReply::ContentOperationNotPermittedError || rep->error() == QNetworkReply::OperationNotImplementedError;
            if (noModelsEndpoint) {
                if (const auto models = fallbackModels(); !models.isEmpty()) {
                    applyModelsInfos(models);
                    return;
                }
            }
            ModelsInfo info;
            info.errorOccured = i18n("Failed to connect to interface at %1: %2", apiUrl(), rep->errorString());
            info.hasError = true;
            Q_EMIT modelsLoadDone(info);
            return;
        }

        GenericNetworkModelAvailableInfos infos;
        const auto json = QJsonDocument::fromJson(rep->readAll());
        // qDebug() << "********************json  " << json;
        const auto models = json["data"_L1].toArray();
        infos.parseModelsInfo(models);
        if (infos.infos().isEmpty()) {
            applyModelsInfos(fallbackModels());
        } else {
            applyModelsInfos(infos.infos());
        }
    });
}

QList<GenericNetworkModelAvailableInfo> GenericNetworkManager::fallbackModels() const
{
    QList<GenericNetworkModelAvailableInfo> models = GenericNetworkServerInfo::defaultModels(mPluginNetworkType);
    const QStringList customModels = mGenericNetworkSettings->customModels();
    for (const QString &identifier : customModels) {
        const bool alreadyExists = std::any_of(models.cbegin(), models.cend(), [&identifier](const GenericNetworkModelAvailableInfo &model) {
            return model.identifier() == identifier;
        });
        if (!alreadyExists) {
            GenericNetworkModelAvailableInfo model;
            model.setIdentifier(identifier);
            models.append(std::move(model));
        }
    }
    return models;
}

void GenericNetworkManager::applyModelsInfos(const QList<GenericNetworkModelAvailableInfo> &modelsInfos)
{
    mAvailableModelsInfos = modelsInfos;
    for (auto &modelInfo : mAvailableModelsInfos) {
        if (GenericNetworkServerInfo::modelSupportsTools(mPluginNetworkType, modelInfo.identifier())) {
            modelInfo.setCapabilities(modelInfo.capabilities() | GenericNetworkModelAvailableInfo::Capability::Tools);
        }
    }
    ModelsInfo info;
    for (const auto &parsedInfo : std::as_const(mAvailableModelsInfos)) {
        TextAutoGenerateText::TextAutoGenerateTextPlugin::ModelInfoNameAndIdentifier i;
        i.identifier = parsedInfo.identifier();
        if (parsedInfo.modelName().isEmpty()) {
            i.modelName = i.identifier;
        } else {
            i.modelName = parsedInfo.modelName();
        }
        info.models.push_back(std::move(i));
    }
    std::sort(info.models.begin(),
              info.models.end(),
              [](const TextAutoGenerateText::TextAutoGenerateTextPlugin::ModelInfoNameAndIdentifier &left,
                 const TextAutoGenerateText::TextAutoGenerateTextPlugin::ModelInfoNameAndIdentifier &right) {
                  return left.modelName.compare(right.modelName, Qt::CaseInsensitive) < 0;
              });

    info.isReady = !info.models.isEmpty();
    info.hasError = false;
    Q_EMIT modelsLoadDone(info);
}

TextAutoGenerateText::TextAutoGenerateReply *GenericNetworkManager::getChatCompletion(const TextAutoGenerateText::TextAutoGenerateTextRequest &request)
{
    if (mApiKey.isEmpty()) {
        qCWarning(AUTOGENERATETEXT_GENERICNETWORK_LOG) << "Api key is missing";
        return nullptr;
    }
    QNetworkRequest req{QUrl::fromUserInput(apiUrl() + chatPath())};
    req.setHeader(QNetworkRequest::ContentTypeHeader, u"application/json"_s);
    req.setRawHeader("Accept"_ba, "application/json"_ba);
    req.setRawHeader("Authorization"_ba, "Bearer "_ba + mApiKey.toLatin1());
    QJsonObject data;
    data["model"_L1] = request.model();
    data["messages"_L1] = request.messages();
    data["temperature"_L1] = temperature(request.model());
    data["stream"_L1] = true;
    addThinking(data, request.model(), ApiType::ChatCompletions);
    QJsonObject streamOptions;
    streamOptions["include_usage"_L1] = true;
    data["stream_options"_L1] = streamOptions;
    if (const QJsonArray array = TextAutoGenerateText::TextAutoGenerateTextToolPluginManager::self()->generateToolsArray(request.tools()); !array.isEmpty()) {
        data["tools"_L1] = array;
        // data["tool_choice"_L1] = u"none"_s;
    }
    if (mGenericNetworkSettings->maxTokens() > 0) {
        if (limitations(mPluginNetworkType) & GenericNetworkManager::Limitation::UseMaxCompletionTokens) {
            data["max_completion_tokens"_L1] = mGenericNetworkSettings->maxTokens();
        } else {
            data["max_tokens"_L1] = mGenericNetworkSettings->maxTokens();
        }
    }
    // qDebug() << " limitations(mPluginNetworkType) " << limitations(mPluginNetworkType);
    if (!(limitations(mPluginNetworkType) & GenericNetworkManager::Limitation::NoSeed)) {
        if (mGenericNetworkSettings->seed() > 0) {
            data["seed"_L1] = mGenericNetworkSettings->seed();
        }
    }
    qCDebug(AUTOGENERATETEXT_GENERICNETWORK_LOG) << " Json: " << data << " req " << req.url();
    auto reply = new GenericNetworkReply{
        TextAutoGenerateText::TextAutoGenerateEngineAccessManager::self()->networkManager()->post(req, QJsonDocument(data).toJson(QJsonDocument::Compact)),
        GenericNetworkReply::RequestTypes::StreamingChat,
        this};
    // Queued: the error is shown in a modal dialog, the reply must be able to finish first
    connect(reply, &GenericNetworkReply::errorOccurred, this, &GenericNetworkManager::errorOccurred, Qt::QueuedConnection);
    connect(reply, &GenericNetworkReply::finished, this, [this, reply] {
        const auto response = reply->readResponse();
        qCDebug(AUTOGENERATETEXT_GENERICNETWORK_LOG) << "response  " << response;
        Q_EMIT finished(response);
    });
    return reply;
}

TextAutoGenerateText::TextAutoGenerateReply *GenericNetworkManager::getCompletion(const TextAutoGenerateText::TextAutoGenerateTextRequest &request)
{
    // TODO
    return getChatCompletion(request);
}

double GenericNetworkManager::temperature(const QString &model) const
{
    return GenericNetworkServerInfo::temperature(pluginNetworkType(), model, mGenericNetworkSettings->temperature());
}

TextAutoGenerateText::TextAutoGenerateReply *GenericNetworkManager::getResponses(const TextAutoGenerateText::TextAutoGenerateTextRequest &request)
{
    if (mApiKey.isEmpty()) {
        qCWarning(AUTOGENERATETEXT_GENERICNETWORK_LOG) << "Api key is missing";
        return nullptr;
    }
    QNetworkRequest req{QUrl::fromUserInput(apiUrl() + chatPath())};
    req.setHeader(QNetworkRequest::ContentTypeHeader, u"application/json"_s);
    req.setRawHeader("Accept"_ba, "application/json"_ba);
    req.setRawHeader("Authorization"_ba, "Bearer "_ba + mApiKey.toLatin1());
    QJsonObject data;
    data["model"_L1] = request.model();
    data["input"_L1] = request.messages();
    data["temperature"_L1] = temperature(request.model());
    data["stream"_L1] = true;
    addThinking(data, request.model(), ApiType::Responses);
    qDebug() << " data " << data;
    QJsonObject streamOptions;
    streamOptions["include_usage"_L1] = true;
    data["stream_options"_L1] = streamOptions;
    if (const QJsonArray array = TextAutoGenerateText::TextAutoGenerateTextToolPluginManager::self()->generateToolsArray(request.tools()); !array.isEmpty()) {
        data["tools"_L1] = array;
        // data["tool_choice"_L1] = u"none"_s;
    }
    if (mGenericNetworkSettings->maxTokens() > 0) {
        if (limitations(mPluginNetworkType) & GenericNetworkManager::Limitation::UseMaxCompletionTokens) {
            data["max_completion_tokens"_L1] = mGenericNetworkSettings->maxTokens();
        } else {
            data["max_tokens"_L1] = mGenericNetworkSettings->maxTokens();
        }
    }
    // qDebug() << " limitations(mPluginNetworkType) " << limitations(mPluginNetworkType);
    if (!(limitations(mPluginNetworkType) & GenericNetworkManager::Limitation::NoSeed)) {
        if (mGenericNetworkSettings->seed() > 0) {
            data["seed"_L1] = mGenericNetworkSettings->seed();
        }
    }
    qCDebug(AUTOGENERATETEXT_GENERICNETWORK_LOG) << " Json: " << data << " req " << req.url();
    auto reply = new GenericNetworkReply{
        TextAutoGenerateText::TextAutoGenerateEngineAccessManager::self()->networkManager()->post(req, QJsonDocument(data).toJson(QJsonDocument::Compact)),
        GenericNetworkReply::RequestTypes::StreamingResponses,
        this};
    // Queued: the error is shown in a modal dialog, the reply must be able to finish first
    connect(reply, &GenericNetworkReply::errorOccurred, this, &GenericNetworkManager::errorOccurred, Qt::QueuedConnection);
    connect(reply, &GenericNetworkReply::finished, this, [this, reply] {
        const auto response = reply->readResponse();
        qCDebug(AUTOGENERATETEXT_GENERICNETWORK_LOG) << "response  " << response;
        Q_EMIT finished(response);
    });
    return reply;
}

GenericNetworkManager::PluginNetworkType GenericNetworkManager::pluginNetworkType() const
{
    return mPluginNetworkType;
}

void GenericNetworkManager::setPluginNetworkType(PluginNetworkType newPluginNetworkType)
{
    mPluginNetworkType = newPluginNetworkType;
}

QString GenericNetworkManager::webSite() const
{
    return GenericNetworkServerInfo::webSite(mPluginNetworkType);
}

QString GenericNetworkManager::chatPath() const
{
    return GenericNetworkServerInfo::chatCompletionPath(mPluginNetworkType);
}

bool GenericNetworkManager::hasCustomUrl() const
{
    return GenericNetworkServerInfo::hasCustomUrl(mPluginNetworkType);
}

QString GenericNetworkManager::apiUrl() const
{
    if (!GenericNetworkServerInfo::hasCustomUrl(mPluginNetworkType)) {
        return GenericNetworkServerInfo::apiUrl(mPluginNetworkType);
    }
    // Paths ("models", "chat/completions") are appended to the url
    QString url = mGenericNetworkSettings->customUrl().trimmed();
    if (!url.isEmpty() && !url.endsWith(u'/')) {
        url += u'/';
    }
    return url;
}

QString GenericNetworkManager::description() const
{
    return GenericNetworkServerInfo::description(mPluginNetworkType);
}

QString GenericNetworkManager::pluginName() const
{
    return GenericNetworkServerInfo::pluginName(mPluginNetworkType);
}

QString GenericNetworkManager::translatedPluginName() const
{
    return GenericNetworkServerInfo::translatedName(mPluginNetworkType);
}

GenericNetworkSettings *GenericNetworkManager::genericNetworkSettings() const
{
    return mGenericNetworkSettings;
}

QList<GenericNetworkModelAvailableInfo> GenericNetworkManager::availableModelsinfos() const
{
    return mAvailableModelsInfos;
}

void GenericNetworkManager::setAvailableModelsInfos(const QList<GenericNetworkModelAvailableInfo> &newInfos)
{
    mAvailableModelsInfos = newInfos;
}

QString GenericNetworkManager::apiKey() const
{
    return mApiKey;
}

void GenericNetworkManager::setApiKey(const QString &newApiKey)
{
    mApiKey = newApiKey;
}

bool GenericNetworkManager::hasCategorySupport(const QString &currentModel, GenericNetworkModelAvailableInfo::Capability capacity) const
{
    for (const auto &modelInfo : mAvailableModelsInfos) {
        // currentModel is the model identifier (see TextAutoGenerateTextModelComboBox)
        if (modelInfo.identifier() == currentModel) {
            return modelInfo.capabilities() & capacity;
        }
    }
    return false;
}

bool GenericNetworkManager::hasVisionSupport(const QString &currentModel) const
{
    return hasCategorySupport(currentModel, GenericNetworkModelAvailableInfo::Capability::Vision);
}

bool GenericNetworkManager::hasToolsSupport(const QString &currentModel) const
{
    return hasCategorySupport(currentModel, GenericNetworkModelAvailableInfo::Capability::Tools);
}

bool GenericNetworkManager::hasOcrSupport(const QString &currentModel) const
{
    return hasCategorySupport(currentModel, GenericNetworkModelAvailableInfo::Capability::Ocr);
}

bool GenericNetworkManager::hasAudioSupport(const QString &currentModel) const
{
    return hasCategorySupport(currentModel, GenericNetworkModelAvailableInfo::Capability::Audio);
}

bool GenericNetworkManager::hasThinkSupport(const QString &currentModel) const
{
    return hasCategorySupport(currentModel, GenericNetworkModelAvailableInfo::Capability::Thinking);
}

GenericNetworkManager::Limitations GenericNetworkManager::limitations(GenericNetworkManager::PluginNetworkType type) const
{
    return GenericNetworkServerInfo::limitations(type);
}

bool GenericNetworkManager::hasSystemMessageSupport() const
{
    if (!(limitations(mPluginNetworkType) & GenericNetworkManager::Limitation::NoSystemMessage)) {
        return true;
    }
    return false;
}

bool GenericNetworkManager::hasTextOnlySupport() const
{
    if (limitations(mPluginNetworkType) & GenericNetworkManager::Limitation::TextOnly) {
        return true;
    }
    return false;
}

void GenericNetworkManager::addThinking(QJsonObject &data, const QString &model, ApiType api) const
{
    const QString level = mGenericNetworkSettings->thinkingLevel();
    if (level.isEmpty()) {
        return;
    }
    if (!GenericNetworkServerInfo::isThinkingLevelSupported(mPluginNetworkType, model, level)) {
        qCWarning(AUTOGENERATETEXT_GENERICNETWORK_LOG) << "Thinking level" << level << "not supported by model" << model;
        return;
    }
    GenericNetworkServerInfo::thinkingJson(data, level, mPluginNetworkType, api);
}

#include "moc_genericnetworkmanager.cpp"
