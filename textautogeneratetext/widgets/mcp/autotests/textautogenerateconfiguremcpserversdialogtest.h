/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <QObject>

class TextAutoGenerateConfigureMcpServersDialogTest : public QObject
{
    Q_OBJECT
public:
    explicit TextAutoGenerateConfigureMcpServersDialogTest(QObject *parent = nullptr);
    ~TextAutoGenerateConfigureMcpServersDialogTest() override = default;

private Q_SLOTS:
    void shouldHaveDefaultValues();
    void shouldSaveServersWhenAccepted_data();
    void shouldSaveServersWhenAccepted();
};
