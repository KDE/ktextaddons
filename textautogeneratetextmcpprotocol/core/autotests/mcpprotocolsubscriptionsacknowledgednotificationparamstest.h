/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <QObject>

class McpProtocolSubscriptionsAcknowledgedNotificationParamsTest : public QObject
{
    Q_OBJECT
public:
    explicit McpProtocolSubscriptionsAcknowledgedNotificationParamsTest(QObject *parent = nullptr);
    ~McpProtocolSubscriptionsAcknowledgedNotificationParamsTest() override = default;

private Q_SLOTS:
    void shouldHaveDefaultValues();
    void shouldConvertJson();
    void shouldRejectMissingRequiredFields();
};
