/*
  SPDX-FileCopyrightText: 2025-2026 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once
#include "textautogeneratetextcore_export.h"
#include <KConfigGroup>
#include <QJsonArray>
#include <QMultiHash>
#include <QObject>
#include <TextAutoGenerateText/TextAutoGenerateAttachmentUtils>
#include <TextAutoGenerateText/TextAutoGenerateMessage>
#include <TextAutoGenerateText/TextAutoGenerateReply>
#include <TextAutoGenerateText/TextAutoGenerateTextRequest>
#include <memory>
class QDebug;
class QAction;
class QJsonObject;
namespace TextAutoGenerateText
{
class TextAutoGenerateTextPluginPrivate;
class TextAutoGenerateManager;
class TextAutoGenerateTextInstance;
/*!
 * \class TextAutoGenerateText::TextAutoGenerateTextPlugin
 * \brief The TextAutoGenerateTextPlugin class
 * \author Laurent Montel <montel@kde.org>
 * \inmodule TextAutoGenerateText
 * \inheaderfile TextAutoGenerateText/TextAutoGenerateTextPlugin
 */
class TEXTAUTOGENERATETEXTCORE_EXPORT TextAutoGenerateTextPlugin : public QObject
{
    Q_OBJECT
public:
    /*!
     * \brief The EngineType enum
     */
    enum class EngineType : uint8_t {
        Local,
        Network,
    };
    /*!
     * \class TextAutoGenerateText::TextAutoGenerateTextPlugin::ModelInfoNameAndIdentifier
     * \inmodule TextAutoGenerateTextCore
     * \inheaderfile TextAutoGenerateText/TextAutoGenerateTextPlugin
     * \brief The ModelInfoNameAndIdentifier class
     */
    struct TEXTAUTOGENERATETEXTCORE_EXPORT ModelInfoNameAndIdentifier {
        /*!
         */
        QString modelName;
        /*!
         */
        QString identifier;
        // Model can answer messages (false for embedding models): only these models are used as fallback model
        /*!
         */
        bool chat = true;
        /*!
         */
        [[nodiscard]] bool isValid() const;
    };

    /*!
     * \class TextAutoGenerateText::TextAutoGenerateTextPlugin::SendToAssistantInfo
     * \inmodule TextAutoGenerateTextCore
     * \inheaderfile TextAutoGenerateText/TextAutoGenerateTextPlugin
     * \brief The SendToAssistantInfo class
     */
    struct TEXTAUTOGENERATETEXTCORE_EXPORT SendToAssistantInfo {
        /*!
         */
        QString message;
        /*!
         */
        QByteArray messageUuid;
        /*!
         */
        QByteArray chatId;
        /*!
         */
        QJsonArray messagesArray;
        /*!
         */
        QList<QByteArray> tools;
        // Number of requests already sent with tool results
        /*!
         */
        int toolTurn = 0;
    };

    /*!
     * \class TextAutoGenerateText::TextAutoGenerateTextPlugin::EditSendInfo
     * \inmodule TextAutoGenerateTextCore
     * \inheaderfile TextAutoGenerateText/TextAutoGenerateTextPlugin
     * \brief The EditSendInfo class
     */
    struct TEXTAUTOGENERATETEXTCORE_EXPORT EditSendInfo {
        /*!
         */
        QString message;
        /*!
         */
        QByteArray messageUuid;
        /*!
         */
        QByteArray chatId;
        /*!
         */
        QList<QByteArray> tools;
        /*!
         */
        QList<TextAutoGenerateText::TextAutoGenerateAttachmentUtils::AttachmentElementInfo> attachmentInfoList;
    };

    /*!
     */
    explicit TextAutoGenerateTextPlugin(TextAutoGenerateText::TextAutoGenerateManager *manager,
                                        TextAutoGenerateText::TextAutoGenerateTextInstance *instance,
                                        QObject *parent = nullptr);
    /*!
     */
    ~TextAutoGenerateTextPlugin() override;

    /*!
     * \class TextAutoGenerateText::TextAutoGenerateTextPlugin::ActivateInstanceActionInfo
     * \inmodule TextAutoGenerateTextCore
     * \inheaderfile TextAutoGenerateText/TextAutoGenerateTextPlugin
     */
    struct ActivateInstanceActionInfo {
        /*!
         */
        QAction *action = nullptr;
        /*!
         */
        QString text;
    };

    /*!
     * \brief activateInstanceAction
     * \return widget as button or other for activate
     */
    [[nodiscard]] virtual ActivateInstanceActionInfo activateInstanceAction();

    /*!
     */
    virtual void clear();
    /*!
     */
    [[nodiscard]] virtual QString translatedPluginName() const = 0;

    /*!
     */
    void setHasError(bool error);

    /*!
     */
    [[nodiscard]] bool ready() const;
    /*!
     */
    void setReady(bool newReady);

    /*!
     */
    virtual void cancelRequest(const QByteArray &uuid);
    /*!
     */
    void sendMessage(const EditSendInfo &info);
    /*!
     */
    void editMessage(const EditSendInfo &info);

    /*!
     */
    [[nodiscard]] virtual QString engineName() const = 0;

    /*!
     */
    [[nodiscard]] virtual QString currentModel() const = 0;
    /*!
     */
    virtual void setCurrentModel(const QString &) = 0;

    /*!
     */
    [[nodiscard]] TextAutoGenerateText::TextAutoGenerateManager *manager() const;
    /*!
     */
    virtual void askToAssistant(const QString &msg) = 0;

    /*!
     */
    virtual void load(const KConfigGroup &config);
    /*!
     */
    virtual void save(KConfigGroup &config);
    /*!
     */
    virtual void remove();

    /*!
     */
    [[nodiscard]] virtual QString displayName() const = 0;
    /*!
     */
    virtual void setDisplayName(const QString &newName) = 0;

    /*!
     */
    [[nodiscard]] QList<TextAutoGenerateText::TextAutoGenerateTextPlugin::ModelInfoNameAndIdentifier> models() const;

    /*!
     */
    [[nodiscard]] QByteArray instanceUuid() const;

    /*!
     */
    [[nodiscard]] virtual TextAutoGenerateText::TextAutoGenerateTextPlugin::EngineType engineType() const = 0;

    /*!
     */
    [[nodiscard]] static QString convertEngineType(TextAutoGenerateText::TextAutoGenerateTextPlugin::EngineType type);

    /*!
     */
    [[nodiscard]] virtual bool hasVisionSupport() const = 0;
    /*!
     */
    [[nodiscard]] virtual bool hasToolsSupport() const = 0;
    /*!
     */
    [[nodiscard]] virtual bool hasOcrSupport() const = 0;
    /*!
     */
    [[nodiscard]] virtual bool hasAudioSupport() const = 0;

    /*!
     */
    [[nodiscard]] virtual bool hasThinkSupport() const = 0;

    /*!
     * Returns the thinking level sent to the server ("low", "high"…).
     * Empty by default: the server default is used.
     */
    [[nodiscard]] virtual QString thinkingLevel() const;

    /*!
     * Sets the thinking level sent to the server.
     * Does nothing by default.
     * \param level The value sent to the server, or an empty string to use the server default
     */
    virtual void setThinkingLevel(const QString &level);

    /*!
     * Returns the thinking levels supported by the current model.
     * Empty by default: no level can be selected.
     * \return List of pairs (value sent to the server, translated label)
     */
    [[nodiscard]] virtual QList<std::pair<QString, QString>> thinkingLevels() const;

    /*!
     * \brief shareNamePrompt
     * \return
     */
    [[nodiscard]] virtual QString shareNamePrompt() const;

    /*!
     * \brief hasSystemMessageSupport
     * \return true if instance has system message support
     */
    [[nodiscard]] virtual bool hasSystemMessageSupport() const;

    /*!
     * \brief hasTextOnlySupport
     * \return true if we just have text only support
     */
    [[nodiscard]] virtual bool hasTextOnlySupport() const;

    /*!
     * Format of tool calls and tool results in messages sent to LLM. OpenAI format by default.
     */
    [[nodiscard]] virtual TextAutoGenerateMessage::ToolCallFormat toolCallFormat() const;

    /*!
     * Send \a request (messages already created) to LLM, without adding messages in a chat.
     * Caller owns returned reply. Returns nullptr when not supported (default).
     */
    [[nodiscard]] virtual TextAutoGenerateText::TextAutoGenerateReply *chatCompletion(const TextAutoGenerateText::TextAutoGenerateTextRequest &request);

    /*!
     * \brief isLocalServer
     * \return
     */
    [[nodiscard]] virtual bool isLocalServer() const;
Q_SIGNALS:
    /*!
     */
    void downloadErrorOccurred(const QString &message);
    /*!
     */
    void initializedDone();
    /*!
     */
    void askToAssistantAnswer(const TextAutoGenerateText::TextAutoGenerateReply::Response &message);
    /*!
     */
    void askToAssistantDone();
    /*!
     */
    void configChanged();
    /*!
     */
    void downloadModelFinished(const QString &modelName);
    /*!
     */
    void callTools(const QList<TextAutoGenerateText::TextAutoGenerateReply::ToolCallArgumentInfo> &info);
    /*!
     */
    void currentModelChanged();

    /*!
     */
    void errorOccurred(QNetworkReply::NetworkError e, const QString &errorString);

    /*!
     */
    void processStartSuccessed();

    /*!
     */
    void processStartFailed(const QString &errorStr);

protected:
    /*!
     */
    virtual void sendToAssistant(const SendToAssistantInfo &info) = 0;
    /*!
     */
    [[nodiscard]] QString fallBackModel() const;
    /*!
     */
    [[nodiscard]] TextAutoGenerateText::TextAutoGenerateTextRequest convertSendToAssistantInfoToTextRequest(const SendToAssistantInfo &info) const;
    /*!
     * LLM asked to call tools: call them and send their results to LLM, which will answer.
     */
    void processToolCalls(const SendToAssistantInfo &info, const TextAutoGenerateText::TextAutoGenerateReply::Response &response);
    /*!
     * Cancel tool calls of message \a uuid (all tool calls if \a uuid is empty).
     * Running requests of MCP servers are cancelled.
     */
    void cancelToolCalls(const QByteArray &uuid);
    /*!
     */
    QMultiHash<TextAutoGenerateText::TextAutoGenerateReply *, std::pair<QByteArray, QMetaObject::Connection>> mConnections;
    /*!
     */
    QList<ModelInfoNameAndIdentifier> mModels;

private:
    TEXTAUTOGENERATETEXTCORE_NO_EXPORT void initializeProgress(const SendToAssistantInfo &info);
    [[nodiscard]] TEXTAUTOGENERATETEXTCORE_NO_EXPORT QJsonObject createPromptMessage() const;
    [[nodiscard]] TEXTAUTOGENERATETEXTCORE_NO_EXPORT QJsonArray createListMessages(const QList<QJsonObject> &objs) const;
    std::unique_ptr<TextAutoGenerateTextPluginPrivate> const d;
};
}
Q_DECLARE_TYPEINFO(TextAutoGenerateText::TextAutoGenerateTextPlugin::SendToAssistantInfo, Q_RELOCATABLE_TYPE);
Q_DECLARE_TYPEINFO(TextAutoGenerateText::TextAutoGenerateTextPlugin::ModelInfoNameAndIdentifier, Q_RELOCATABLE_TYPE);
Q_DECLARE_TYPEINFO(TextAutoGenerateText::TextAutoGenerateTextPlugin::EditSendInfo, Q_RELOCATABLE_TYPE);
TEXTAUTOGENERATETEXTCORE_EXPORT QDebug operator<<(QDebug d, const TextAutoGenerateText::TextAutoGenerateTextPlugin::SendToAssistantInfo &t);
TEXTAUTOGENERATETEXTCORE_EXPORT QDebug operator<<(QDebug d, const TextAutoGenerateText::TextAutoGenerateTextPlugin::ModelInfoNameAndIdentifier &t);
TEXTAUTOGENERATETEXTCORE_EXPORT QDebug operator<<(QDebug d, const TextAutoGenerateText::TextAutoGenerateTextPlugin::EditSendInfo &t);
