/*
  SPDX-FileCopyrightText: 2025-2026 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "textautogeneratemanagertest.h"
#include "core/localdatabase/textautogeneratelocaldatabasemanager.h"
#include "core/models/textautogeneratechatsmodel.h"
#include "core/models/textautogeneratemessagesmodel.h"
#include "core/textautogeneratemanager.h"
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTest>

using namespace Qt::Literals::StringLiterals;

QTEST_GUILESS_MAIN(TextAutoGenerateManagerTest)

TextAutoGenerateManagerTest::TextAutoGenerateManagerTest(QObject *parent)
    : QObject{parent}
{
    QStandardPaths::setTestModeEnabled(true);
}

void TextAutoGenerateManagerTest::shouldHaveDefaultValues()
{
    const TextAutoGenerateText::TextAutoGenerateManager w;
    QVERIFY(w.currentChatId().isEmpty());
    QVERIFY(w.textAutoGenerateChatsModel());
    QVERIFY(!w.showArchived());
    QVERIFY(!w.debug());
}

void TextAutoGenerateManagerTest::shouldIsFavorite()
{
    const TextAutoGenerateText::TextAutoGenerateManager w;
    QVERIFY(!w.chatIsFavorite({}));
}

void TextAutoGenerateManagerTest::shouldSetDebug()
{
    qputenv("TEXTAUTOGENERATE_DEBUGGING", "1");
    const TextAutoGenerateText::TextAutoGenerateManager w;
    QVERIFY(w.debug());
}

void TextAutoGenerateManagerTest::shouldEmitCurrentChatIdChangedWhenReset()
{
    TextAutoGenerateText::TextAutoGenerateManager w;
    const QSignalSpy spy(&w, &TextAutoGenerateText::TextAutoGenerateManager::currentChatIdChanged);

    w.setCurrentChatId("chat-1");
    QCOMPARE(spy.count(), 1);
    QCOMPARE(w.currentChatId(), "chat-1"_ba);

    w.resetCurrentChatId();
    QCOMPARE(spy.count(), 2);
    QVERIFY(w.currentChatId().isEmpty());
}
void TextAutoGenerateManagerTest::shouldCreateEphemeralChatWithoutChangingCurrentChat()
{
    TextAutoGenerateText::TextAutoGenerateManager w;
    w.setCurrentChatId("chat-1");
    const QSignalSpy spy(&w, &TextAutoGenerateText::TextAutoGenerateManager::currentChatIdChanged);

    const QByteArray chatId = w.createEphemeralChat();
    QVERIFY(!chatId.isEmpty());
    // The current chat (main window) is not changed
    QCOMPARE(w.currentChatId(), "chat-1"_ba);
    QCOMPARE(spy.count(), 0);

    const TextAutoGenerateText::TextAutoGenerateChat chat = w.textAutoGenerateChatsModel()->chat(chatId);
    QCOMPARE(chat.identifier(), chatId);
    QCOMPARE(chat.persistence(), TextAutoGenerateText::TextAutoGenerateChat::Persistence::Ephemeral);
    QVERIFY(w.messagesModelFromChatId(chatId));
    QVERIFY(w.textAutoGenerateChatsModel()->isInitialized(chatId));

    w.removeDiscussion(chatId);
    QVERIFY(w.textAutoGenerateChatsModel()->chat(chatId).identifier().isEmpty());
}

void TextAutoGenerateManagerTest::shouldResetCurrentChatIdWhenRemovingCurrentChat()
{
    TextAutoGenerateText::TextAutoGenerateManager w;
    const QByteArray chatId = w.createEphemeralChat();
    w.setCurrentChatId(chatId);
    const QSignalSpy spy(&w, &TextAutoGenerateText::TextAutoGenerateManager::currentChatIdChanged);

    w.removeDiscussion(chatId);
    QVERIFY(w.currentChatId().isEmpty());
    QCOMPARE(spy.count(), 1);
    QVERIFY(w.textAutoGenerateChatsModel()->chat(chatId).identifier().isEmpty());
}

void TextAutoGenerateManagerTest::shouldKeepCurrentChatIdWhenRemovingAnotherChat()
{
    TextAutoGenerateText::TextAutoGenerateManager w;
    const QByteArray currentChatId = w.createEphemeralChat();
    const QByteArray otherChatId = w.createEphemeralChat();
    w.setCurrentChatId(currentChatId);
    const QSignalSpy spy(&w, &TextAutoGenerateText::TextAutoGenerateManager::currentChatIdChanged);

    w.removeDiscussion(otherChatId);
    QCOMPARE(w.currentChatId(), currentChatId);
    QCOMPARE(spy.count(), 0);
    QVERIFY(w.textAutoGenerateChatsModel()->chat(otherChatId).identifier().isEmpty());
    QCOMPARE(w.textAutoGenerateChatsModel()->chat(currentChatId).identifier(), currentChatId);
}

void TextAutoGenerateManagerTest::shouldReturnIdentifierOfNewChat()
{
    TextAutoGenerateText::TextAutoGenerateManager w;
    const QByteArray chatId = w.createNewChat(u"title"_s, TextAutoGenerateText::TextAutoGenerateChat::Persistence::Ephemeral);
    QVERIFY(!chatId.isEmpty());
    const TextAutoGenerateText::TextAutoGenerateChat chat = w.textAutoGenerateChatsModel()->chat(chatId);
    QCOMPARE(chat.identifier(), chatId);
    QCOMPARE(chat.title(), u"title"_s);
    w.removeDiscussion(chatId);
}

void TextAutoGenerateManagerTest::shouldNotCreateChatWhenHistoryIsKeptEmpty()
{
    TextAutoGenerateText::TextAutoGenerateManager w;
    const qsizetype savedChats = w.databaseManager()->loadChats().count();
    w.loadHistory(TextAutoGenerateText::TextAutoGenerateManager::EmptyHistory::KeepEmpty);
    QCOMPARE(w.textAutoGenerateChatsModel()->chats().count(), savedChats);
}

void TextAutoGenerateManagerTest::shouldCancelAnswerInProgress()
{
    TextAutoGenerateText::TextAutoGenerateManager w;
    QVERIFY(!w.cancelRequest("unknown"_ba));

    const QByteArray chatId = w.createEphemeralChat();
    QVERIFY(!w.cancelRequest(chatId));

    TextAutoGenerateText::TextAutoGenerateMessage answer;
    answer.setUuid("answer"_ba);
    answer.setSender(TextAutoGenerateText::TextAutoGenerateMessage::Sender::Assistant);
    answer.setInProgress(true);
    w.addMessage(chatId, answer);

    QVERIFY(w.cancelRequest(chatId));
    QVERIFY(!w.messagesModelFromChatId(chatId)->message("answer"_ba).inProgress());
    // Nothing left to cancel
    QVERIFY(!w.cancelRequest(chatId));
    w.removeDiscussion(chatId);
}

void TextAutoGenerateManagerTest::shouldCancelAnswerOfRemovedMessage()
{
    // GIVEN the first question was edited: its answer is in progress again
    TextAutoGenerateText::TextAutoGenerateManager w;
    const QByteArray chatId = w.createEphemeralChat();
    for (const QByteArray &uuid : {"question1"_ba, "answer1"_ba, "question2"_ba, "answer2"_ba}) {
        TextAutoGenerateText::TextAutoGenerateMessage message;
        message.setUuid(uuid);
        w.addMessage(chatId, message);
    }
    w.changeInProgress(chatId, "answer1"_ba, true);

    // WHEN
    w.removeMessage(chatId, "question2"_ba);

    // THEN
    QVERIFY(w.chatInProgress(chatId));

    // WHEN
    w.removeMessage(chatId, "question1"_ba);

    // THEN
    QVERIFY(!w.chatInProgress(chatId));
}

void TextAutoGenerateManagerTest::shouldStayInProgressUntilLastAnswer_data()
{
    QTest::addColumn<bool>("cancel");

    QTest::newRow("finished") << false;
    QTest::newRow("canceled") << true;
}

void TextAutoGenerateManagerTest::shouldStayInProgressUntilLastAnswer()
{
    QFETCH(bool, cancel);

    // GIVEN
    TextAutoGenerateText::TextAutoGenerateManager w;
    const QByteArray chatId = w.createEphemeralChat();
    QSignalSpy statusSpy(&w, &TextAutoGenerateText::TextAutoGenerateManager::chatInProgressStatusChanged);
    for (const QByteArray &uuid : {"answer1"_ba, "answer2"_ba}) {
        TextAutoGenerateText::TextAutoGenerateMessage message;
        message.setUuid(uuid);
        w.addMessage(chatId, message);
        w.changeInProgress(chatId, uuid, true);
    }
    const auto endAnswer = [&](const QByteArray &uuid) {
        if (cancel) {
            QVERIFY(w.cancelRequest(chatId, w.messagesModelFromChatId(chatId)->indexForUuid(uuid)));
        } else {
            w.changeInProgress(chatId, uuid, false);
        }
    };

    QCOMPARE(statusSpy.count(), 1);

    // WHEN
    endAnswer("answer1"_ba);

    // THEN
    QVERIFY(w.chatInProgress(chatId));
    QCOMPARE(statusSpy.count(), 1);

    // WHEN
    endAnswer("answer2"_ba);

    // THEN
    QVERIFY(!w.chatInProgress(chatId));
    QCOMPARE(statusSpy.count(), 2);
}

void TextAutoGenerateManagerTest::shouldCancelAllAnswersInProgress()
{
    // GIVEN
    TextAutoGenerateText::TextAutoGenerateManager w;
    const QByteArray chatId = w.createEphemeralChat();
    for (const QByteArray &uuid : {"question1"_ba, "answer1"_ba, "question2"_ba, "answer2"_ba, "question3"_ba, "answer3"_ba}) {
        TextAutoGenerateText::TextAutoGenerateMessage message;
        message.setUuid(uuid);
        w.addMessage(chatId, message);
        if (uuid.startsWith("answer")) {
            w.changeInProgress(chatId, uuid, true);
        }
    }

    // WHEN
    w.removeMessage(chatId, "question3"_ba);

    // THEN the other answers are still in progress
    QVERIFY(w.chatInProgress(chatId));

    // WHEN
    QVERIFY(w.cancelRequest(chatId));

    // THEN
    QVERIFY(!w.chatInProgress(chatId));
    QVERIFY(!w.messagesModelFromChatId(chatId)->message("answer1"_ba).inProgress());
    QVERIFY(!w.messagesModelFromChatId(chatId)->message("answer2"_ba).inProgress());
}

void TextAutoGenerateManagerTest::shouldNotDuplicateAnswerInProgress()
{
    // GIVEN
    TextAutoGenerateText::TextAutoGenerateManager w;
    w.setPluginWasInitialized(true);
    const QByteArray chatId = w.createEphemeralChat();
    TextAutoGenerateText::TextAutoGenerateMessage message;
    message.setUuid("answer1"_ba);
    w.addMessage(chatId, message);
    w.changeInProgress(chatId, message.uuid(), true);
    auto messagesModel = w.messagesModelFromChatId(chatId);
    messagesModel->setToolStatusInfo(message.uuid(), u"tool"_s);
    for (const auto role : {TextAutoGenerateText::TextAutoGenerateMessagesModel::TextToSpeechInProgressRole,
                            TextAutoGenerateText::TextAutoGenerateMessagesModel::EditingRole,
                            TextAutoGenerateText::TextAutoGenerateMessagesModel::MouseHoverRole}) {
        QVERIFY(messagesModel->setData(messagesModel->index(0, 0), true, role));
    }

    // WHEN
    w.duplicateChat(chatId, {});

    // THEN
    const QByteArray copyId = w.currentChatId();
    QVERIFY(copyId != chatId);
    QCOMPARE(w.messagesModelFromChatId(copyId)->messages().count(), 1);
    const TextAutoGenerateText::TextAutoGenerateMessage copy = w.messagesModelFromChatId(copyId)->messages().constFirst();
    QVERIFY(!copy.inProgress());
    QVERIFY(copy.toolStatus().isEmpty());
    QVERIFY(!copy.textToSpeechInProgress());
    QVERIFY(!copy.editingMode());
    QVERIFY(!copy.mouseHover());
    QVERIFY(w.chatInProgress(chatId));

    // WHEN
    message.setUuid("answer2"_ba);
    w.addMessage(copyId, message);
    w.changeInProgress(copyId, message.uuid(), true);
    w.changeInProgress(copyId, message.uuid(), false);

    // THEN
    QVERIFY(!w.chatInProgress(copyId));

    w.removeDiscussion(copyId);
}

void TextAutoGenerateManagerTest::shouldUpdateCodeBlockLinksOfDuplicatedMessage()
{
    // GIVEN
    TextAutoGenerateText::TextAutoGenerateManager w;
    w.setPluginWasInitialized(true);
    const QByteArray chatId = w.createEphemeralChat();
    TextAutoGenerateText::TextAutoGenerateMessage message;
    message.setUuid("answer1"_ba);
    message.setContent(u"```cpp\nint a;\n```\n"_s);
    message.generateHtml();
    QVERIFY(message.htmlGenerated().contains(u"copy:/answer1-"_s));
    w.addMessage(chatId, message);

    // WHEN
    w.duplicateChat(chatId, {});

    // THEN
    const QByteArray copyId = w.currentChatId();
    const TextAutoGenerateText::TextAutoGenerateMessage copy = w.messagesModelFromChatId(copyId)->messages().constFirst();
    QVERIFY(copy.htmlGenerated().contains(u"copy:/%1-"_s.arg(QString::fromLatin1(copy.uuid()))));
    QVERIFY(!copy.htmlGenerated().contains(u"copy:/answer1-"_s));

    w.removeDiscussion(copyId);
}

#include "moc_textautogeneratemanagertest.cpp"
