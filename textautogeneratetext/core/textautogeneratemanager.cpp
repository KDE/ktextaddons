/*
  SPDX-FileCopyrightText: 2025-2026 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "textautogeneratemanager.h"
#include "core/jobs/textautogeneratepurgeexpiredchatsjob.h"
#include "core/localdatabase/textautogeneratelocaldatabasemanager.h"
#include "core/localdatabase/textautogeneratelocaldatabaseutils.h"
#include "core/mcp/textautogeneratemcptoolsmanager.h"
#include "core/models/textautogeneratechatsmodel.h"
#include "core/models/textautogeneratemessagesmodel.h"
#include "core/textautogenerateagentprompskillmanager.h"
#include "core/textautogeneratefilecache.h"
#include "core/textautogenerateprojectsmanager.h"
#include "core/textautogeneratesettings.h"
#include "core/textautogeneratetagsmanager.h"
#include "core/textautogeneratetextutils.h"
#include "core/tools/textautogeneratetexttoolinternalinterface.h"
#include "core/tools/textautogeneratetexttoolpluginconfirmation.h"
#include "core/tools/textautogeneratetexttoolpluginmanager.h"
#include "core/tools/textautogeneratetoolcalljob.h"
#include "textautogeneratechatsettings.h"
#include "textautogenerateengineloader.h"
#include "textautogeneratesearchmessage.h"
#include "textautogeneratetextclient.h"
#include "textautogeneratetextcore_debug.h"
#include "textautogeneratetextglobalconfig.h"
#include "textautogeneratetextinstancesmanager.h"
#include "textautogeneratetextplugin.h"
#include <TextAutoGenerateText/TextAutoGenerateProject>
#include <TextAutoGenerateText/TextAutoGenerateTag>
#include <TextAutoGenerateTextMcpProtocolCore/McpServerManager>

#if HAVE_KTEXTADDONS_TEXTAUTOGENERATE_DBUS_SUPPORT
#include "textautogeneratemanageradaptor.h"
#include <QDBusConnection>
#endif
#if HAVE_KTEXTADDONS_TEXT_TO_SPEECH_SUPPORT
#include "core/texttospeech/textautogeneratetexttospeechenqueuemanager.h"
#endif

#include <KLocalizedString>
using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateText;

#if HAVE_KTEXTADDONS_TEXTAUTOGENERATE_DBUS_SUPPORT
static QString newDBusObjectName()
{
    static int s_count = 0;
    QString name(u"/TEXTAUTOGENERATEMANGER_TextAutoGenerateManager"_s);
    if (s_count++) {
        name += u'_';
        name += QString::number(s_count);
    }
    return name;
}
#endif
TextAutoGenerateManager::TextAutoGenerateManager(QObject *parent)
    : QObject{parent}
    , mTextAutoGenerateChatsModel(new TextAutoGenerateChatsModel(this))
    , mDatabaseManager(new TextAutoGenerateLocalDatabaseManager)
    , mTextAutoGenerateChatSettings(new TextAutoGenerateChatSettings(this))
    , mTextAutoGenerateFileCache(new TextAutoGenerateFileCache)
    , mTextAutoGenerateTextInstancesManager(new TextAutoGenerateTextInstancesManager(this, this))
    , mTextAutoGenerateSettings(new TextAutoGenerateSettings())
#if HAVE_KTEXTADDONS_TEXT_TO_SPEECH_SUPPORT
    , mTextAutoGenerateTextToSpeechEnqueueManager(new TextAutoGenerateTextToSpeechEnqueueManager(this))
#endif
    , mTextAutoGenerateAgentPrompSkillManager(new TextAutoGenerateAgentPrompSkillManager(this))
    , mTextAutoGenerateTextMcpServerManager(new TextAutoGenerateTextMcpProtocolCore::McpServerManager(this))
    , mTextAutoGenerateMcpToolsManager(new TextAutoGenerateMcpToolsManager(mTextAutoGenerateTextMcpServerManager, this))
    , mTextAutoGenerateTextToolPluginConfirmation(new TextAutoGenerateTextToolPluginConfirmation)
    , mTextAutoGenerateTagsManager(new TextAutoGenerateTagsManager(this))
    , mTextAutoGenerateProjectsManager(new TextAutoGenerateProjectsManager(this))
{
    mTextAutoGenerateTextMcpServerManager->loadServers();
    // Sampling requests of MCP servers are sent to current LLM
    mTextAutoGenerateMcpToolsManager->setPluginProvider([this]() {
        return textAutoGeneratePlugin();
    });
    mTextAutoGenerateChatsModel->setTextAutoGenerateChatSettings(mTextAutoGenerateChatSettings.get());
    mTextAutoGenerateChatsModel->setTextAutoGenerateTagsManager(mTextAutoGenerateTagsManager);
    mTextAutoGenerateTagsManager->setTags(mDatabaseManager->loadTags());
    mTextAutoGenerateChatsModel->setTextAutoGenerateProjectsManager(mTextAutoGenerateProjectsManager);
    mTextAutoGenerateProjectsManager->setProjects(mDatabaseManager->loadProjects());

    // Load TextAutoGenerateTextToolPluginManager
    TextAutoGenerateTextToolPluginManager::self()->setManager(this);

    mDebug = !qEnvironmentVariableIsEmpty("TEXTAUTOGENERATE_DEBUGGING");

#if HAVE_KTEXTADDONS_TEXTAUTOGENERATE_DBUS_SUPPORT
    new TextAutoGenerateManagerAdaptor(this);

    QDBusConnection dbus = QDBusConnection::sessionBus();
    const QString dbusPath = newDBusObjectName();
    setProperty("uniqueDBusPath", dbusPath);
    const QString dbusInterface = u"org.kde.textautogeneratetext.TextAutoGenerateManager"_s;
    dbus.registerObject(dbusPath, this);
    dbus.connect(QString(), QString(), dbusInterface, u"chatListChanged"_s, this, SLOT(slotChatListChanged(QString)));
#endif

    connect(mTextAutoGenerateChatsModel,
            &QAbstractItemModel::dataChanged,
            this,
            [this](const QModelIndex &topLeft, const QModelIndex &, const QList<int> &roles) {
                if (roles.contains(TextAutoGenerateChatsModel::Title) || roles.contains(TextAutoGenerateChatsModel::Favorite)
                    || roles.contains(TextAutoGenerateChatsModel::Archived)) {
                    const QByteArray chatId = topLeft.data(TextAutoGenerateChatsModel::Identifier).toByteArray();
                    const TextAutoGenerateChat chat = mTextAutoGenerateChatsModel->chat(chatId);
                    mDatabaseManager->insertOrUpdateChat(chat);
                }
            });
    connect(this, &TextAutoGenerateManager::configChanged, this, &TextAutoGenerateManager::loadEngine);
    mTextAutoGenerateSettings->load();
    mTextAutoGenerateAgentPrompSkillManager->load();
    mTextAutoGenerateChatSettings->loadChatPendingTypedInfo();
}

TextAutoGenerateManager::~TextAutoGenerateManager()
{
    if (textAutoGeneratePlugin()) {
        textAutoGeneratePlugin()->cancelRequest({});
        textAutoGeneratePlugin()->deleteLater();
    }
    delete mTextAutoGenerateSettings;
}

TextAutoGenerateManager::Category TextAutoGenerateManager::convertStringToCategory(const QString &str)
{
    if (str == "tools"_L1) {
        return Category::Tools;
    } else if (str == "small"_L1) {
        return Category::Small;
    } else if (str == "medium"_L1) {
        return Category::Medium;
    } else if (str == "big"_L1) {
        return Category::Big;
    } else if (str == "huge"_L1) {
        return Category::Huge;
    } else if (str == "multilingual"_L1) {
        return Category::Multilingual;
    } else if (str == "code"_L1) {
        return Category::Code;
    } else if (str == "math"_L1) {
        return Category::Math;
    } else if (str == "vision"_L1) {
        return Category::Vision;
    } else if (str == "embedding"_L1) {
        return Category::Embedding;
    } else if (str == "reasoning"_L1) {
        return Category::Reasoning;
    } else if (str == "cloud"_L1) {
        return Category::Cloud;
    } else if (str == "thinking"_L1) {
        return Category::Thinking;
    }
    qCWarning(TEXTAUTOGENERATETEXT_CORE_LOG) << "Impossible to convert " << str;
    return Category::Unknown;
}

QString TextAutoGenerateManager::convertCategoryToI18n(TextAutoGenerateManager::Category cat)
{
    switch (cat) {
    case Category::Unknown:
        return {};
    case Category::Tools:
        return i18n("Tools");
    case Category::Small:
        return i18n("Small");
    case Category::Medium:
        return i18n("Medium");
    case Category::Big:
        return i18n("Big");
    case Category::Huge:
        return i18n("Huge");
    case Category::Multilingual:
        return i18n("Multilingual");
    case Category::Code:
        return i18n("Code");
    case Category::Math:
        return i18n("Math");
    case Category::Vision:
        return i18n("Vision");
    case Category::Embedding:
        return i18n("Embedding");
    case Category::Reasoning:
        return i18n("Reasoning");
    case Category::Cloud:
        return i18n("Cloud");
    case Category::Thinking:
        return i18n("Thinking");
    }
    qCWarning(TEXTAUTOGENERATETEXT_CORE_LOG) << "Missing translating Category " << static_cast<int>(cat);
    return {};
}

void TextAutoGenerateManager::askToAssistant(const QString &msg)
{
    if (textAutoGeneratePlugin()) {
        textAutoGeneratePlugin()->askToAssistant(msg);
    } else {
        qCWarning(TEXTAUTOGENERATETEXT_CORE_LOG) << "Impossible to initialize plugin";
    }
}

void TextAutoGenerateManager::ask(const TextAutoGenerateText::TextAutoGenerateManager::AskMessageInfo &info)
{
    Q_EMIT askMessageRequested(info);
}

QByteArray TextAutoGenerateManager::createNewChat(const QString &title, TextAutoGenerateChat::Persistence persistence)
{
    // Switch back to not archived list
    setShowArchived(false);
    const QByteArray chatId = addChat(title, persistence);
    switchToChatId(chatId);
    Q_EMIT discussionListIsEmpty(false);
    return chatId;
}

QByteArray TextAutoGenerateManager::createEphemeralChat()
{
    const QByteArray chatId = addChat({}, TextAutoGenerateChat::Persistence::Ephemeral);
    // It's not the current chat, so connect its messages model now
    initializeMessagesModel(chatId);
    return chatId;
}

QByteArray TextAutoGenerateManager::addChat(const QString &title, TextAutoGenerateChat::Persistence persistence)
{
    TextAutoGenerateChat chat;
    const QByteArray chatId = TextAutoGenerateTextUtils::generateUUid();
    chat.setIdentifier(chatId);
    chat.setTitle(title);
    chat.setPersistence(persistence);
    if (persistence == TextAutoGenerateChat::Persistence::Ephemeral) {
        mDatabaseManager->addEphemeralChat(chatId);
    }
    // Don't mark it as initialized here: there's no message to load from database yet, but the messages model still
    // needs to be connected in checkInitializedMessagesModel() so that generated answers are stored in database.
    mTextAutoGenerateChatsModel->addChat(chat);
    mDatabaseManager->insertOrUpdateChat(chat);
    return chatId;
}

void TextAutoGenerateManager::askStartOllama()
{
    if (mPluginWasInitialized) {
        Q_EMIT startOllamaRequested();
    } else {
        mAskStartOllama = true;
    }
}

bool TextAutoGenerateManager::hasChatInProgress() const
{
    return textAutoGenerateChatsModel()->hasChatInProgress();
}

void TextAutoGenerateManager::switchToChatId(const QByteArray &chatId)
{
    if (!mPluginWasInitialized) {
        mSwitchToChatId = chatId;
    } else {
        setCurrentChatId(chatId);
    }
}

QStringList TextAutoGenerateManager::chatsList() const
{
    return mDatabaseManager->chatsList();
}

void TextAutoGenerateManager::updateMessageInfo(const QByteArray &chatId, const QByteArray &uuid, const TextAutoGenerateAnswerInfo &messageInfo)
{
    if (auto messagesModel = messagesModelFromChatId(chatId); messagesModel) {
        messagesModel->updateMessageInfo(uuid, messageInfo);
    } else {
        qCWarning(TEXTAUTOGENERATETEXT_CORE_LOG) << "Impossible to find model for " << chatId;
    }
}

void TextAutoGenerateManager::replaceContent(const QByteArray &chatId,
                                             const QByteArray &uuid,
                                             const TextAutoGenerateText::TextAutoGenerateReply::Response &content,
                                             const QList<TextAutoGenerateAttachmentUtils::AttachmentElementInfo> &attachementInfoList)
{
    if (auto messagesModel = messagesModelFromChatId(chatId); messagesModel) {
        messagesModel->replaceContent(uuid, content, attachementInfoList); // TODO use tools
    } else {
        qCWarning(TEXTAUTOGENERATETEXT_CORE_LOG) << "Impossible to find model for " << chatId;
    }
}

bool TextAutoGenerateManager::chatInProgress(const QByteArray &chatId) const
{
    if (chatId.isEmpty()) {
        qCWarning(TEXTAUTOGENERATETEXT_CORE_LOG) << "TextAutoGenerateManager::chatInProgress chatid is empty it's a bug!!!!";
        return false;
    }
    return textAutoGenerateChatsModel()->chatInProgress(chatId);
}

void TextAutoGenerateManager::updateChatInProgressStatus(const QByteArray &chatId)
{
    const auto messagesModel = messagesModelFromChatId(chatId);
    if (!messagesModel) {
        return;
    }
    // Several answers can be in progress
    const QList<TextAutoGenerateMessage> messages = messagesModel->messages();
    const bool inProgress = std::any_of(messages.cbegin(), messages.cend(), [](const TextAutoGenerateMessage &msg) {
        return msg.inProgress();
    });
    if (textAutoGenerateChatsModel()->chatInProgress(chatId) == inProgress) {
        return;
    }
    textAutoGenerateChatsModel()->setChatInProgress(chatId, inProgress);
    Q_EMIT chatInProgressStatusChanged(chatId, inProgress);
    if (chatId == currentChatId()) {
        Q_EMIT chatInProgressChanged(inProgress);
    }
}

bool TextAutoGenerateManager::pluginWasInitialized() const
{
    return mPluginWasInitialized;
}

void TextAutoGenerateManager::setPluginWasInitialized(bool newPluginWasInitialized)
{
    mPluginWasInitialized = newPluginWasInitialized;
}

void TextAutoGenerateManager::switchToChat(const QString &chatName)
{
    if (!mPluginWasInitialized) {
        mSwitchToChatName = chatName;
    } else {
        setCurrentChatId(textAutoGenerateChatsModel()->chatIdFromChatName(chatName));
    }
}

TextAutoGenerateChatSettings *TextAutoGenerateManager::textAutoGenerateChatSettings() const
{
    return mTextAutoGenerateChatSettings.get();
}

TextAutoGenerateTextInstancesManager *TextAutoGenerateManager::textAutoGenerateTextInstancesManager() const
{
    return mTextAutoGenerateTextInstancesManager;
}

TextAutoGenerateToolCallJob *TextAutoGenerateManager::createToolCallJob(const QByteArray &chatId,
                                                                        const QByteArray &uuid,
                                                                        const QList<TextAutoGenerateReply::ToolCallArgumentInfo> &info,
                                                                        const QList<QByteArray> &activeTools)
{
    auto job = new TextAutoGenerateToolCallJob(chatId, uuid, info, this);
    job->setTextAutoGenerateTextToolInternalInterface(mTextAutoGenerateTextToolInternalInterface);
    job->setTextAutoGenerateMcpToolsManager(mTextAutoGenerateMcpToolsManager);
    job->setTextAutoGenerateTextToolPluginConfirmation(mTextAutoGenerateTextToolPluginConfirmation.get());
    job->setActiveTools(activeTools);
    connect(job, &TextAutoGenerateToolCallJob::toolInProgress, this, [this, chatId, uuid](const QString &info) {
        if (auto messagesModel = messagesModelFromChatId(chatId); messagesModel) {
            messagesModel->setToolStatusInfo(uuid, info);
        } else {
            qCWarning(TEXTAUTOGENERATETEXT_CORE_LOG) << "Impossible to find model for " << chatId;
        }
        Q_EMIT toolInProgress(info);
    });
    return job;
}

TextAutoGenerateToolCallJob *TextAutoGenerateManager::callTools(const QByteArray &chatId,
                                                                const QByteArray &uuid,
                                                                const QList<TextAutoGenerateReply::ToolCallArgumentInfo> &info,
                                                                const QList<QByteArray> &activeTools)
{
    auto job = createToolCallJob(chatId, uuid, info, activeTools);
    connect(job, &TextAutoGenerateToolCallJob::finished, this, &TextAutoGenerateManager::slotPluginFinished);
    job->start();
    return job;

    // qDebug() << "TextAutoGenerateManager::callTools chatId : " << chatId << " uuid : " << uuid << " info: " << info;
}

void TextAutoGenerateManager::changeInProgress(const QByteArray &chatId, const QByteArray &uuid, bool inProgress)
{
    if (auto messagesModel = messagesModelFromChatId(chatId); messagesModel) {
        messagesModel->changeInProgress(uuid, inProgress);
        updateChatInProgressStatus(chatId);
        if (!inProgress) {
            // TODO Q_EMIT answerGeneratedDone();
        }
    } else {
        qCWarning(TEXTAUTOGENERATETEXT_CORE_LOG) << "Impossible to find model for " << chatId;
    }
}

TextAutoGenerateChatsModel *TextAutoGenerateManager::textAutoGenerateChatsModel() const
{
    return mTextAutoGenerateChatsModel;
}

TextAutoGenerateEngineLoader *TextAutoGenerateManager::textAutoGenerateEngineLoader() const
{
    return mTextAutoGenerateTextInstancesManager->textAutoGenerateEngineLoader();
}

bool TextAutoGenerateManager::showArchived() const
{
    return mShowArchived;
}

void TextAutoGenerateManager::setShowArchived(bool newShowArchived)
{
    if (mShowArchived != newShowArchived) {
        mShowArchived = newShowArchived;
        Q_EMIT showArchiveChanged();
    }
}

void TextAutoGenerateManager::loadHistory()
{
    loadHistory(EmptyHistory::CreateChat);
}

void TextAutoGenerateManager::loadHistory(TextAutoGenerateText::TextAutoGenerateManager::EmptyHistory emptyHistory)
{
    const bool needPurge = !mPurgeDone;
    mPurgeDone = true;
    QList<TextAutoGenerateChat> chats = mDatabaseManager->loadChats();
    const QList<TextAutoGenerateChat> currentChats = mTextAutoGenerateChatsModel->chats();
    for (const auto &chat : currentChats) {
        if (chat.isEphemeral()) {
            chats.append(chat);
        }
    }
    const bool createChat = emptyHistory == EmptyHistory::CreateChat;
    if (chats.isEmpty()) {
        if (createChat) {
            createNewChat();
        }
    } else {
        mTextAutoGenerateChatsModel->setChats(chats);
        if (needPurge) {
            purgeExpiredChats();
        }
        if (createChat && mTextAutoGenerateChatsModel->isEmpty()) {
            createNewChat();
        }
    }
}

void TextAutoGenerateManager::purgeExpiredChats()
{
    auto job = new TextAutoGeneratePurgeExpiredChatsJob(this, this);
    job->setExcludeFavoriteChats(TextAutogenerateTextGlobalConfig::self()->excludeFavoriteChat());
    job->setHistoryRetentionDays(TextAutogenerateTextGlobalConfig::self()->historyRetentionDays());
    job->start();
}

QString TextAutoGenerateManager::generateEngineDisplayName() const
{
    QString displayName;
    const auto *plugin = textAutoGeneratePlugin();
    if (plugin) {
        displayName = u"%1 (%2)"_s.arg(plugin->translatedPluginName(), TextAutoGenerateTextPlugin::convertEngineType(plugin->engineType()));
    }
    return displayName;
}

TextAutoGenerateTextPlugin *TextAutoGenerateManager::textAutoGeneratePlugin() const
{
    return mTextAutoGenerateTextInstancesManager->textAutoGeneratePlugin();
}

void TextAutoGenerateManager::forkDiscussionUntilMessage(const QByteArray &chatId, const QByteArray &uuid)
{
    duplicateChat(chatId, uuid);
}

void TextAutoGenerateManager::removeMessage(const QByteArray &chatId, const QByteArray &uuid)
{
    if (auto messagesModel = messagesModelFromChatId(chatId); messagesModel) {
        if (const QModelIndex index = messagesModel->indexForUuid(uuid); index.isValid()) {
            // Next messages are removed too
            cancelAnswersFrom(chatId, index.row());
        }
        const QList<QByteArray> lst = messagesModel->removeDiscussion(uuid);
        for (const auto &b : lst) {
            mDatabaseManager->deleteMessage(chatId, QString::fromLatin1(b));
        }
    }
}

QString TextAutoGenerateManager::systemPrompt() const
{
    return mTextAutoGenerateSettings->systemPrompt();
}

void TextAutoGenerateManager::setSystemPrompt(const QString &newSystemPrompt)
{
    mTextAutoGenerateSettings->setSystemPrompt(newSystemPrompt);
}

bool TextAutoGenerateManager::cancelRequest(const QByteArray &chatId, const QModelIndex &index)
{
    if (auto messagesModel = messagesModelFromChatId(chatId); messagesModel) {
        const bool canceled = messagesModel->cancelRequest(index);
        updateChatInProgressStatus(chatId);
        return canceled;
    }
    return false;
}

bool TextAutoGenerateManager::cancelRequest(const QByteArray &chatId)
{
    return cancelAnswersFrom(chatId, 0);
}

bool TextAutoGenerateManager::cancelAnswersFrom(const QByteArray &chatId, int firstRow)
{
    auto messagesModel = messagesModelFromChatId(chatId);
    if (!messagesModel) {
        return false;
    }
    bool canceled = false;
    const QList<TextAutoGenerateMessage> messages = messagesModel->messages();
    for (int row = firstRow; row < messages.count(); ++row) {
        const TextAutoGenerateMessage &message = messages.at(row);
        if (!message.inProgress()) {
            continue;
        }
        if (messagesModel->cancelRequest(messagesModel->index(row, 0))) {
            canceled = true;
        }
        if (auto plugin = textAutoGeneratePlugin(); plugin) {
            plugin->cancelRequest(message.uuid());
        }
    }
    if (canceled) {
        updateChatInProgressStatus(chatId);
    }
    return canceled;
}

void TextAutoGenerateManager::duplicateChat(const QByteArray &chatId, const QByteArray &untilMessageUUid)
{
    if (chatId.isEmpty()) {
        qCWarning(TEXTAUTOGENERATETEXT_CORE_LOG) << "chatId is empty. It's a bug";
        return;
    }
    auto messagesModel = messagesModelFromChatId(chatId);
    if (!messagesModel) {
        qCWarning(TEXTAUTOGENERATETEXT_CORE_LOG) << "Impossible to find model for " << chatId;
        return;
    }
    const auto messages = messagesModel->messages();
    const TextAutoGenerateChat chat = mTextAutoGenerateChatsModel->chat(chatId);
    createNewChat(chat.title());
    QList<TextAutoGenerateMessage> newMessages;
    QMap<QByteArray, QByteArray> convertUuid;
    newMessages.reserve(qsizetype(messages.size()));
    for (const auto &m : messages) {
        TextAutoGenerateMessage newMsg = m;
        newMsg.setUuid(TextAutoGenerateTextUtils::generateUUid());
        // Actions in progress (answer, tool, speech, editing) belong to the original message
        newMsg.setInProgress(false);
        newMsg.setToolStatus({});
        newMsg.setTextToSpeechInProgress(false);
        newMsg.setEditingMode(false);
        newMsg.setMouseHover(false);
        // Links of code blocks contain the uuid
        newMsg.generateHtml();
        convertUuid.insert(m.uuid(), newMsg.uuid());
        newMessages.append(std::move(newMsg));
        if (m.uuid() == untilMessageUUid) {
            break;
        }
    }
    for (auto &m : newMessages) {
        if (convertUuid.contains(m.answerUuid())) {
            m.setAnswerUuid(convertUuid.value(m.answerUuid()));
        }
        addMessage(currentChatId(), m);
    }
}

void TextAutoGenerateManager::archiveDiscussion(const QByteArray &chatId, bool archive)
{
    mTextAutoGenerateChatsModel->archiveDiscussion(chatId, archive);
}

void TextAutoGenerateManager::changeFavoriteHistory(const QByteArray &chatId, bool favorite)
{
    mTextAutoGenerateChatsModel->changeFavorite(chatId, favorite);
}

void TextAutoGenerateManager::removeDiscussion(const QByteArray &chatId)
{
    if (!chatId.isEmpty()) {
        cancelRequest(chatId);
        // Reset before removing it, so widgets can release its messages model while it still exists.
        if (chatId == mCurrentChatId) {
            resetCurrentChatId();
        }
        mTextAutoGenerateChatsModel->removeDiscussion(chatId);
        // Drop the pending typed info too, otherwise it survives the discussion it belongs to.
        mTextAutoGenerateChatSettings->remove(chatId);
        mDatabaseManager->deleteChat(chatId);
    }
    verifyListEmpty();
}

void TextAutoGenerateManager::verifyListEmpty()
{
    if (mShowArchived) {
        Q_EMIT discussionListIsEmpty(true);
    } else {
        Q_EMIT discussionListIsEmpty(mTextAutoGenerateChatsModel->isEmpty() && !mTextAutoGenerateChatsModel->hasAtLeastOneNotArchivedChat());
    }
}

void TextAutoGenerateManager::addMessage(const QByteArray &chatId, const TextAutoGenerateMessage &msg)
{
    if (auto messagesModel = messagesModelFromChatId(chatId); messagesModel) {
        mDatabaseManager->insertOrReplaceMessage(chatId, msg);
        messagesModel->addMessage(msg);
        // Update chat
        const TextAutoGenerateChat chat = mTextAutoGenerateChatsModel->chat(chatId);
        mDatabaseManager->insertOrUpdateChat(chat);
    }
}

QModelIndex TextAutoGenerateManager::refreshAnswer(const QByteArray &chatId, const QByteArray &uuid) const
{
    if (auto messagesModel = messagesModelFromChatId(chatId); messagesModel) {
        return messagesModel->refreshAnswer(uuid);
    }
    return {};
}

QByteArray TextAutoGenerateManager::currentChatId() const
{
    return mCurrentChatId;
}

void TextAutoGenerateManager::goToMessage(const QByteArray &chatId, const QByteArray &messageId)
{
    if (const auto messagesModel = messagesModelFromChatId(chatId); !messagesModel) {
        qCWarning(TEXTAUTOGENERATETEXT_CORE_LOG) << "Impossible to find channel" << chatId;
        return;
    }
    setCurrentChatId(chatId);
    setShowArchived(mTextAutoGenerateChatsModel->chatIsArchived(mCurrentChatId));
    Q_EMIT showMessageId(messageId);
}

bool TextAutoGenerateManager::chatIsFavorite(const QByteArray &chatId) const
{
    if (chatId.isEmpty()) {
        return false;
    }
    return mTextAutoGenerateChatsModel->chatIsFavorited(chatId);
}

bool TextAutoGenerateManager::chatIsPersisted(const QByteArray &chatId) const
{
    if (chatId.isEmpty()) {
        return false;
    }
    return mTextAutoGenerateChatsModel->chatIsPersisted(chatId);
}

QString TextAutoGenerateManager::localDatabasePath() const
{
    return TextAutoGenerateLocalDatabaseUtils::localDatabasePath();
}

QList<TextAutoGenerateSearchMessage> TextAutoGenerateManager::searchTextInDatabase(const QString &searchText)
{
    return mDatabaseManager->searchTextInDatabase(mTextAutoGenerateChatsModel->chatsId(), searchText);
}

void TextAutoGenerateManager::resetCurrentChatId()
{
    setCurrentChatId({});
}

void TextAutoGenerateManager::setCurrentChatId(const QByteArray &newCurrentChatId)
{
    if (mCurrentChatId != newCurrentChatId) {
        mCurrentChatId = newCurrentChatId;
        checkInitializedMessagesModel();
        Q_EMIT currentChatIdChanged();
    }
}

void TextAutoGenerateManager::checkInitializedMessagesModel()
{
    if (!mCurrentChatId.isEmpty()) {
        initializeMessagesModel(mCurrentChatId);
    }
}

void TextAutoGenerateManager::initializeMessagesModel(const QByteArray &chatId)
{
    if (!mTextAutoGenerateChatsModel->isInitialized(chatId)) {
        if (auto messagesModel = messagesModelFromChatId(chatId); messagesModel) {
            QList<TextAutoGenerateMessage> messages = mDatabaseManager->loadMessages(chatId);
            // Sort messages
            std::sort(messages.begin(), messages.end(), [](const TextAutoGenerateMessage &left, const TextAutoGenerateMessage &right) {
                if (left.dateTime() == right.dateTime()) {
                    if (left.sender() == TextAutoGenerateMessage::Sender::User) {
                        return true;
                    }
                }
                return left.dateTime() < right.dateTime();
            });

            messagesModel->setMessages(messages);
            connect(messagesModel,
                    &QAbstractItemModel::dataChanged,
                    this,
                    [this, chatId, messagesModel](const QModelIndex &topLeft, const QModelIndex &, const QList<int> &roles) {
                        if (roles.contains(TextAutoGenerateMessagesModel::MessageHtmlGeneratedRole)) {
                            const QByteArray uuid = topLeft.data(TextAutoGenerateMessagesModel::UuidRole).toByteArray();
                            const TextAutoGenerateMessage msg = messagesModel->message(uuid);
                            mDatabaseManager->insertOrReplaceMessage(chatId, msg);
                        }
                        mTextAutoGenerateChatsModel->messagesChanged(chatId);
                    });
            connect(messagesModel, &QAbstractItemModel::rowsRemoved, this, [this, chatId]() {
                mTextAutoGenerateChatsModel->messagesChanged(chatId);
            });
            connect(messagesModel, &QAbstractItemModel::rowsInserted, this, [this, chatId]() {
                mTextAutoGenerateChatsModel->messagesChanged(chatId);
            });
        }
        mTextAutoGenerateChatsModel->setInitialized(chatId, true);
    }
}

TextAutoGenerateMessagesModel *TextAutoGenerateManager::messagesModelFromChatId(const QByteArray &chatId) const
{
    if (chatId.isEmpty()) {
        qCWarning(TEXTAUTOGENERATETEXT_CORE_LOG) << "TextAutoGenerateManager::messagesModelFromChatId chatid is empty it's a bug!!!!";
        return nullptr;
    }
    return textAutoGenerateChatsModel()->messagesModel(chatId);
}

void TextAutoGenerateManager::loadEngine()
{
    if (textAutoGeneratePlugin()) {
        disconnect(textAutoGeneratePlugin());
        // delete textAutoGeneratePlugin();
    }
    mTextAutoGenerateTextInstancesManager->loadInstances();
    // No instance, or none enabled
    if (!textAutoGeneratePlugin()) {
        qCDebug(TEXTAUTOGENERATETEXT_CORE_LOG) << "We need to add instances";
        Q_EMIT needToAddInstances();
        Q_EMIT pluginsInitializedDone();
        return;
    }

    connect(textAutoGeneratePlugin(),
            &TextAutoGenerateText::TextAutoGenerateTextPlugin::processStartSuccessed,
            this,
            &TextAutoGenerateManager::instanceProcessOk);

    connect(textAutoGeneratePlugin(), &TextAutoGenerateText::TextAutoGenerateTextPlugin::processStartFailed, this, &TextAutoGenerateManager::instanceFailed);

    connect(textAutoGeneratePlugin(),
            &TextAutoGenerateText::TextAutoGenerateTextPlugin::currentModelChanged,
            this,
            &TextAutoGenerateManager::currentModelChanged);

    connect(textAutoGeneratePlugin(), &TextAutoGenerateText::TextAutoGenerateTextPlugin::configChanged, this, &TextAutoGenerateManager::pluginConfigChanged);

    connect(textAutoGeneratePlugin(),
            &TextAutoGenerateText::TextAutoGenerateTextPlugin::downloadModelFinished,
            this,
            &TextAutoGenerateManager::downloadModelFinished);
    connect(textAutoGeneratePlugin(),
            &TextAutoGenerateText::TextAutoGenerateTextPlugin::downloadErrorOccurred,
            this,
            &TextAutoGenerateManager::downloadErrorOccured);
    connect(textAutoGeneratePlugin(), &TextAutoGenerateText::TextAutoGenerateTextPlugin::errorOccurred, this, &TextAutoGenerateManager::errorOccurred);

    connect(textAutoGeneratePlugin(), &TextAutoGenerateText::TextAutoGenerateTextPlugin::initializedDone, this, [this]() {
        setPluginWasInitialized(true);
        if (mAskStartOllama) {
            Q_EMIT startOllamaRequested();
        }
        if (!mSwitchToChatId.isEmpty()) {
            setCurrentChatId(mSwitchToChatId);
            mSwitchToChatId.clear();
        }
        if (!mSwitchToChatName.isEmpty()) {
            switchToChat(mSwitchToChatName);
            mSwitchToChatName.clear();
        }
        Q_EMIT pluginsInitializedDone();
    });
    Q_EMIT loadEngineDone();
}

void TextAutoGenerateManager::checkEngineStatus()
{
    Q_EMIT loadEngineDone();
}

void TextAutoGenerateManager::importChat(const QString &title, const QList<TextAutoGenerateText::TextAutoGenerateMessage> &msgs)
{
    createNewChat(title);
    if (auto messagesModel = messagesModelFromChatId(currentChatId()); messagesModel) {
        messagesModel->setMessages(msgs);
        saveCurrentChatInDataBase(currentChatId(), true);
    } else {
        qCWarning(TEXTAUTOGENERATETEXT_CORE_LOG) << "Impossible to import file";
    }
}

void TextAutoGenerateManager::setChatPersistence(const QByteArray &chatId, TextAutoGenerateChat::Persistence persistence)
{
    mTextAutoGenerateChatsModel->setChatPersistence(chatId, persistence);
    if (persistence == TextAutoGenerateChat::Persistence::Ephemeral) {
        mDatabaseManager->addEphemeralChat(chatId);
    } else {
        mDatabaseManager->removeEphemeralChat(chatId);
    }
}

void TextAutoGenerateManager::saveCurrentChatInDataBase(const QByteArray &chatId, bool force)
{
    if (chatId.isEmpty()) {
        qCWarning(TEXTAUTOGENERATETEXT_CORE_LOG) << "Current Chat Id is empty it's a bug";
        return;
    }
    const bool ephemeral = mTextAutoGenerateChatsModel->chat(chatId).persistence() == TextAutoGenerateChat::Persistence::Ephemeral;
    if (!ephemeral && !force) {
        qCWarning(TEXTAUTOGENERATETEXT_CORE_LOG) << "Chat is already saved in database: chatId: " << chatId;
        return;
    }

    if (auto model = mTextAutoGenerateChatsModel->messagesModel(chatId); model) {
        const auto msgs = model->messages();
        if (msgs.isEmpty()) {
            return;
        }
        if (ephemeral) {
            setChatPersistence(chatId, TextAutoGenerateChat::Persistence::Persisted);
        }

        const auto chat = mTextAutoGenerateChatsModel->chat(chatId);
        // Insert chat in database
        mDatabaseManager->insertOrUpdateChat(chat);
        // Save each message in database
        for (const auto &m : msgs) {
            mDatabaseManager->insertOrReplaceMessage(chatId, m);
        }
#if HAVE_KTEXTADDONS_TEXTAUTOGENERATE_DBUS_SUPPORT
        const QString ourIdentifier = u"%1/%2"_s.arg(QDBusConnection::sessionBus().baseService(), property("uniqueDBusPath").toString());
        Q_EMIT chatListChanged(ourIdentifier);
#endif
    } else {
        qCWarning(TEXTAUTOGENERATETEXT_CORE_LOG) << "No message model found for: " << chatId;
        return;
    }
}

void TextAutoGenerateManager::slotChatListChanged([[maybe_unused]] const QString &id)
{
#if HAVE_KTEXTADDONS_TEXTAUTOGENERATE_DBUS_SUPPORT
    qCDebug(TEXTAUTOGENERATETEXT_CORE_LOG) << "TextAutoGenerateManager::slotChatListChanged :" << id;
    if (const QString ourIdentifier = u"%1/%2"_s.arg(QDBusConnection::sessionBus().baseService(), property("uniqueDBusPath").toString()); id != ourIdentifier) {
        loadHistory();
    }
#endif
}

void TextAutoGenerateManager::slotPluginFinished(const TextAutoGenerateText::TextAutoGenerateTextToolPlugin::TextToolPluginInfo &info)
{
    TextAutoGenerateText::TextAutoGenerateReply::Response content;
    content.response = info.content;
    // content.info =
    replaceContent(info.chatId, info.messageUuid, content, info.attachementInfoList);
    changeInProgress(info.chatId, info.messageUuid, false);
}

TextAutoGenerateTagsManager *TextAutoGenerateManager::textAutoGenerateTagsManager() const
{
    return mTextAutoGenerateTagsManager;
}

QList<QByteArray> TextAutoGenerateManager::chatTags(const QByteArray &chatId) const
{
    return mTextAutoGenerateChatsModel->chatTags(chatId);
}

void TextAutoGenerateManager::setChatTags(const QByteArray &chatId, const QList<QByteArray> &tags)
{
    if (mTextAutoGenerateChatsModel->setChatTags(chatId, tags)) {
        saveChat(chatId);
    }
}

void TextAutoGenerateManager::saveChat(const QByteArray &chatId)
{
    mDatabaseManager->insertOrUpdateChat(mTextAutoGenerateChatsModel->chat(chatId));
}

void TextAutoGenerateManager::updateTags(const QList<TextAutoGenerateTag> &tags)
{
    const QList<TextAutoGenerateTag> previousTags = mTextAutoGenerateTagsManager->tags();
    for (const TextAutoGenerateTag &previousTag : previousTags) {
        const auto sameIdentifier = [&](const TextAutoGenerateTag &tag) {
            return tag.identifier() == previousTag.identifier();
        };
        if (std::none_of(tags.cbegin(), tags.cend(), sameIdentifier)) {
            mDatabaseManager->deleteTag(previousTag.identifier());
            const QList<QByteArray> modifiedChats = mTextAutoGenerateChatsModel->removeTagFromChats(previousTag.identifier());
            for (const QByteArray &chatId : modifiedChats) {
                saveChat(chatId);
            }
        }
    }
    for (const TextAutoGenerateTag &tag : tags) {
        if (!previousTags.contains(tag)) {
            mDatabaseManager->insertOrUpdateTag(tag);
        }
    }
    mTextAutoGenerateTagsManager->setTags(tags);
}

TextAutoGenerateProjectsManager *TextAutoGenerateManager::textAutoGenerateProjectsManager() const
{
    return mTextAutoGenerateProjectsManager;
}

QByteArray TextAutoGenerateManager::chatProject(const QByteArray &chatId) const
{
    return mTextAutoGenerateChatsModel->chatProject(chatId);
}

void TextAutoGenerateManager::setChatProject(const QByteArray &chatId, const QByteArray &projectId)
{
    if (mTextAutoGenerateChatsModel->setChatProject(chatId, projectId)) {
        saveChat(chatId);
    }
}

void TextAutoGenerateManager::updateProjects(const QList<TextAutoGenerateProject> &projects)
{
    const QList<TextAutoGenerateProject> previousProjects = mTextAutoGenerateProjectsManager->projects();
    for (const TextAutoGenerateProject &previousProject : previousProjects) {
        const auto sameIdentifier = [&](const TextAutoGenerateProject &project) {
            return project.identifier() == previousProject.identifier();
        };
        if (std::none_of(projects.cbegin(), projects.cend(), sameIdentifier)) {
            mDatabaseManager->deleteProject(previousProject.identifier());
            const QList<QByteArray> modifiedChats = mTextAutoGenerateChatsModel->removeProjectFromChats(previousProject.identifier());
            for (const QByteArray &chatId : modifiedChats) {
                saveChat(chatId);
            }
        }
    }
    for (const TextAutoGenerateProject &project : projects) {
        if (!previousProjects.contains(project)) {
            mDatabaseManager->insertOrUpdateProject(project);
        }
    }
    mTextAutoGenerateProjectsManager->setProjects(projects);
}

TextAutoGenerateAgentPrompSkillManager *TextAutoGenerateManager::textAutoGenerateAgentPrompSkillManager() const
{
    return mTextAutoGenerateAgentPrompSkillManager;
}

bool TextAutoGenerateManager::haveInsertText() const
{
    return TextAutoGenerateMessage::allowInsertText();
}

void TextAutoGenerateManager::setHaveInsertText(bool newHaveInsertText)
{
    TextAutoGenerateMessage::setAllowInsertText(newHaveInsertText);
}

QJsonArray TextAutoGenerateManager::internalToolsMetaData() const
{
    return TextAutoGenerateTextToolPluginManager::self()->internalToolsMetaData();
}

TextAutoGenerateTextToolInternalInterface *TextAutoGenerateManager::textAutoGenerateTextToolInternalInterface() const
{
    return mTextAutoGenerateTextToolInternalInterface;
}

void TextAutoGenerateManager::setTextAutoGenerateTextToolInternalInterface(
    TextAutoGenerateTextToolInternalInterface *newTextAutoGenerateTextToolInternalInterface)
{
    mTextAutoGenerateTextToolInternalInterface = newTextAutoGenerateTextToolInternalInterface;
}

TextAutoGenerateMcpToolsManager *TextAutoGenerateManager::textAutoGenerateMcpToolsManager() const
{
    return mTextAutoGenerateMcpToolsManager;
}

TextAutoGenerateTextToolPluginConfirmation *TextAutoGenerateManager::textAutoGenerateTextToolPluginConfirmation() const
{
    return mTextAutoGenerateTextToolPluginConfirmation.get();
}

TextAutoGenerateTextMcpProtocolCore::McpServerManager *TextAutoGenerateManager::textAutoGenerateTextMcpServerManager() const
{
    return mTextAutoGenerateTextMcpServerManager;
}

TextAutoGenerateLocalDatabaseManager *TextAutoGenerateManager::databaseManager() const
{
    return mDatabaseManager.get();
}

QString TextAutoGenerateManager::generateAttachmentTemporaryFile(const QByteArray &attachmentId) const
{
    return mTextAutoGenerateFileCache->cacheFilePath(attachmentId);
}

void TextAutoGenerateManager::setDebug(bool newDebug)
{
    mDebug = newDebug;
}

bool TextAutoGenerateManager::debug() const
{
    return mDebug;
}

#if HAVE_KTEXTADDONS_TEXT_TO_SPEECH_SUPPORT
TextAutoGenerateTextToSpeechEnqueueManager *TextAutoGenerateManager::textAutoGenerateTextToSpeechEnqueueManager() const
{
    return mTextAutoGenerateTextToSpeechEnqueueManager;
}
#endif

void TextAutoGenerateManager::slotAboutToSynthesizeChanged(qsizetype previousId, qsizetype currentId)
{
    // qDebug() << " previousId " << previousId << " currentId " << currentId;
#if HAVE_KTEXTADDONS_TEXT_TO_SPEECH_SUPPORT
    if (previousId != -1) {
        if (const TextAutoGenerateTextToSpeechEnqueueInfo info = mTextAutoGenerateTextToSpeechEnqueueManager->value(previousId); info.isValid()) {
            if (auto messagesModel = messagesModelFromChatId(info.chatId()); messagesModel) {
                messagesModel->changeTextToSpeechInProgress(info.messageId(), false);
            } else {
                qCWarning(TEXTAUTOGENERATETEXT_CORE_LOG) << "Impossible to find model for " << info.chatId();
            }
        }
        // qDebug() << " enqueue list " << mTextAutoGenerateTextToSpeechEnqueueManager->enqueueList() << "previousId " << previousId;
    }
    if (currentId != -1) {
        if (const TextAutoGenerateTextToSpeechEnqueueInfo info = mTextAutoGenerateTextToSpeechEnqueueManager->value(currentId); info.isValid()) {
            if (auto messagesModel = messagesModelFromChatId(info.chatId()); messagesModel) {
                messagesModel->changeTextToSpeechInProgress(info.messageId(), true);
            } else {
                qCWarning(TEXTAUTOGENERATETEXT_CORE_LOG) << "Impossible to find model for " << info.chatId();
            }
            // qDebug() << " enqueue list " << mTextAutoGenerateTextToSpeechEnqueueManager->enqueueList() << "currentId " << currentId;
        }
    } else {
        mTextAutoGenerateTextToSpeechEnqueueManager->clear();
        // qDebug() << mTextAutoGenerateTextToSpeechEnqueueManager->enqueueList();
    }
#endif
}

QDebug operator<<(QDebug d, const TextAutoGenerateText::TextAutoGenerateManager::AskMessageInfo &t)
{
    d.space() << "message:" << t.message;
    d.space() << "attachments:" << t.attachments;
    d.space() << "tools:" << t.tools;
    return d;
}

bool TextAutoGenerateText::TextAutoGenerateManager::AskMessageInfo::isValid() const
{
    return !message.isEmpty() || !attachments.isEmpty() || !tools.isEmpty();
}

#include "moc_textautogeneratemanager.cpp"
