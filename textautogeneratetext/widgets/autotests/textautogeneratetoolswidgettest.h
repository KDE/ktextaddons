/*
  SPDX-FileCopyrightText: 2025-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <QObject>

class TextAutoGenerateToolsWidgetTest : public QObject
{
    Q_OBJECT
public:
    explicit TextAutoGenerateToolsWidgetTest(QObject *parent = nullptr);
    ~TextAutoGenerateToolsWidgetTest() override = default;

private Q_SLOTS:
    void shouldHaveDefaultValues();
    void shouldShowMcpServers();
    void shouldRestoreMcpServerSelection();
    void shouldSelectMcpTools();
    void shouldReconnectModifiedMcpServer();
    void shouldIgnoreToolsNotProvidedByServer();
    void shouldIgnoreToolsOfServerWithoutTools();
    void shouldKeepConfigureDialogEnabled();
    void shouldDefineHandlersBeforeConnectingToDefaultServers_data();
    void shouldDefineHandlersBeforeConnectingToDefaultServers();
    void shouldShowConfirmationInExistingWindow();
    void shouldShowQuestionInWindowOfChat_data();
    void shouldShowQuestionInWindowOfChat();
    void shouldShowQuestionOfHiddenChatInMainWindow();
    void shouldShowQuestionOfSharedChatInQuickAsk();
    void shouldAnswerServerWhenWindowIsDeleted_data();
    void shouldAnswerServerWhenWindowIsDeleted();
    void shouldSendAnswerOfLlmWhenSamplingIsAccepted();
    void shouldKeepQuestionEnabled_data();
    void shouldKeepQuestionEnabled();
    void shouldOnlySendToolsWithModelSupport_data();
    void shouldOnlySendToolsWithModelSupport();
    void shouldSelectMcpGroup();
    void shouldShowMcpServerError();
    void shouldKeepSelectionWhenToolsCannotBeListed();
    void shouldOnlySaveModifiedMcpServer();
    void shouldRestoreDefaultLocalTools();
};
