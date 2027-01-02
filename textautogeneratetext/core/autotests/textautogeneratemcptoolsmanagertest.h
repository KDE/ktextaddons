/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <QObject>

class TextAutoGenerateMcpToolsManagerTest : public QObject
{
    Q_OBJECT
public:
    explicit TextAutoGenerateMcpToolsManagerTest(QObject *parent = nullptr);
    ~TextAutoGenerateMcpToolsManagerTest() override = default;

private Q_SLOTS:
    void shouldSanitizeName();
    void shouldReplaceToolNames();
    void shouldConnectAndListTools();
    void shouldReportErrorForInvalidServer();
    void shouldReportErrorWhenToolsCannotBeListed();
    void shouldKeepToolsWhenRefreshFails_data();
    void shouldKeepToolsWhenRefreshFails();
    void shouldDeleteFailedClientWhenRetrying();
    void shouldStopModifiedServerBeforeRestartingIt();
    void shouldDisconnectWhenServerIsDisabled();
    void shouldRefreshToolsWhenListChanged();
    void shouldFilterAllowedTools();
    void shouldCreateUniqueNames();
    void shouldConvertToolIdentifiers();
    void shouldSelectTools();
    void shouldPrepareServers();
    void shouldPrepareInvalidServer();
    void shouldNotCallCallbackWhenContextIsDeleted();
    void shouldCallCallbackAfterTimeout();
    void shouldAnswerElicitationRequest();
    void shouldAssociateToolCallsInProgressToChat();
    void shouldAnswerSamplingRequest();
    void shouldConvertToRoots();
    void shouldAnswerRootsList();
};
