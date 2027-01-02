/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/
#pragma once

#include <QObject>

class TextAutoGenerateToolExchangeDetailsDialogTest : public QObject
{
    Q_OBJECT
public:
    explicit TextAutoGenerateToolExchangeDetailsDialogTest(QObject *parent = nullptr);
    ~TextAutoGenerateToolExchangeDetailsDialogTest() override = default;

private Q_SLOTS:
    void shouldHaveDefaultValues();
};
