/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <QObject>

class TextAutoGenerateListViewDelegateTest : public QObject
{
    Q_OBJECT
public:
    explicit TextAutoGenerateListViewDelegateTest(QObject *parent = nullptr);
    ~TextAutoGenerateListViewDelegateTest() override = default;

private Q_SLOTS:
    void shouldShowHandWhereClickDoesSomething_data();
    void shouldShowHandWhereClickDoesSomething();
    void shouldShowHandOnLink();
    void shouldShowWhatsThisOnInfoIcon();
    void shouldShowHandOnFileWithIdentifier();
    void shouldNotRelayoutTextWhenHovering_data();
    void shouldNotRelayoutTextWhenHovering();
    void shouldMeasureTextAgain();
    void shouldShowMessageState();
};
