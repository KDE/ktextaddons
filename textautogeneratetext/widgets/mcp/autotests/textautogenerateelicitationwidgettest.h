/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <QObject>

class TextAutoGenerateElicitationWidgetTest : public QObject
{
    Q_OBJECT
public:
    explicit TextAutoGenerateElicitationWidgetTest(QObject *parent = nullptr);
    ~TextAutoGenerateElicitationWidgetTest() override = default;
private Q_SLOTS:
    void shouldHaveDefaultValues();
    void shouldCreateFormEditors();
    void shouldShowUrl();
    void shouldReturnContent();
    void shouldValidateConstraints();
};
