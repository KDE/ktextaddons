/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/
#pragma once

#include <QObject>

class TextAutoGenerateToolExchangeDetailsWidgetTest : public QObject
{
    Q_OBJECT
public:
    explicit TextAutoGenerateToolExchangeDetailsWidgetTest(QObject *parent = nullptr);
    ~TextAutoGenerateToolExchangeDetailsWidgetTest() override = default;

private Q_SLOTS:
    void shouldHaveDefaultValues();
    void shouldShowDetails();
    void shouldFormatResult();
};
