/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <QObject>

class TextAutoGeneratePurgeExpiredChatsJobTest : public QObject
{
    Q_OBJECT
public:
    explicit TextAutoGeneratePurgeExpiredChatsJobTest(QObject *parent = nullptr);
    ~TextAutoGeneratePurgeExpiredChatsJobTest() override = default;

private Q_SLOTS:
    void shouldHaveDefaultValues();
    void shouldPurgeExpiredChats_data();
    void shouldPurgeExpiredChats();
};
