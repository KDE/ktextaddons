/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <QObject>

class TextAutoGenerateToolsCategoryWidgetTest : public QObject
{
    Q_OBJECT
public:
    explicit TextAutoGenerateToolsCategoryWidgetTest(QObject *parent = nullptr);
    ~TextAutoGenerateToolsCategoryWidgetTest() override = default;

private Q_SLOTS:
    void shouldHaveDefaultValues();
    void shouldGroupToolsByCategory();
    void shouldCheckAllToolsOfCategory();
    void shouldShowPartiallyCheckedCategory();
    void shouldIgnoreUnknownTools();
};
