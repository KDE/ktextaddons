/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <QObject>

class TextAutoGenerateToolExchangeTest : public QObject
{
    Q_OBJECT
public:
    explicit TextAutoGenerateToolExchangeTest(QObject *parent = nullptr);
    ~TextAutoGenerateToolExchangeTest() override = default;

private Q_SLOTS:
    void shouldHaveDefaultValues();
    void shouldAppendToolExchange();
    void shouldTruncatePreview();
    void shouldRebuildInfoFromJson();
    void shouldMatchResultByNameWithoutId();
    void shouldCompareOnlyExchange();
    void shouldReturnFullDetails();
    void shouldReturnFullDetailsWithoutId();
};
