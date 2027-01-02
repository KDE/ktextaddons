/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <QObject>

class McpServerStreamableHttpTest : public QObject
{
    Q_OBJECT
public:
    explicit McpServerStreamableHttpTest(QObject *parent = nullptr);
    ~McpServerStreamableHttpTest() override = default;

private Q_SLOTS:
    void shouldNotStartWithInvalidUrl();
    void shouldExchangeMessagesWithClient();
    void shouldRejectRequestWithoutSession();
    void shouldAcceptStatelessDiscover();
    void shouldRequireSessionForDiscoverWithoutStatelessHeaders();
    void shouldRejectStatelessHeaderMismatch_data();
    void shouldRejectStatelessHeaderMismatch();
    void shouldAcceptStatelessRequest();
    void shouldCancelStatelessRequestWhenConnectionIsClosed();
    void shouldSendSubscriptionNotificationsInListenStream();
    void shouldRejectStatelessBatch();
    void shouldRejectStatelessGetAndDelete();
    void shouldRejectRequestWithUnknownSession();
    void shouldRejectInvalidRequests();
    void shouldAnswerBatch();
    void shouldTerminateSession();
    void shouldRejectRequestWithoutValidToken_data();
    void shouldRejectRequestWithoutValidToken();
    void shouldAcceptRequestWithValidToken();
    void shouldCheckOriginBeforeToken();
    void shouldExchangeMessagesWithClientUsingToken();
    void shouldExchangeMessagesWithClientUsingAuthToken();
    void shouldRejectClientWithWrongAuthToken();
};
