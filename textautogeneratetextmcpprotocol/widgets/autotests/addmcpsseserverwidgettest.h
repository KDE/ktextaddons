/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QObject>

class AddMcpSseServerWidgetTest : public QObject
{
    Q_OBJECT
public:
    explicit AddMcpSseServerWidgetTest(QObject *parent = nullptr);
    ~AddMcpSseServerWidgetTest() override = default;

private Q_SLOTS:
    void shouldHaveDefaultValues();
    void shouldLoadSaveAuthToken();
};
