/*
  SPDX-FileCopyrightText: 2025-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QObject>

class TextAutoGenerateManagerTest : public QObject
{
    Q_OBJECT
public:
    explicit TextAutoGenerateManagerTest(QObject *parent = nullptr);
    ~TextAutoGenerateManagerTest() override = default;
private Q_SLOTS:
    void shouldHaveDefaultValues();
    void shouldIsFavorite();
    void shouldSetDebug();
    void shouldEmitCurrentChatIdChangedWhenReset();
    void shouldCreateEphemeralChatWithoutChangingCurrentChat();
    void shouldResetCurrentChatIdWhenRemovingCurrentChat();
    void shouldKeepCurrentChatIdWhenRemovingAnotherChat();
    void shouldReturnIdentifierOfNewChat();
    void shouldNotCreateChatWhenHistoryIsKeptEmpty();
    void shouldCancelAnswerInProgress();
    void shouldCancelAnswerOfRemovedMessage();
    void shouldCancelAllAnswersInProgress();
    void shouldStayInProgressUntilLastAnswer_data();
    void shouldStayInProgressUntilLastAnswer();
    void shouldNotDuplicateAnswerInProgress();
    void shouldUpdateCodeBlockLinksOfDuplicatedMessage();
};
