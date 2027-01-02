/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <QObject>

class TextAutoGenerateBlockCMarkSupportTest : public QObject
{
    Q_OBJECT
public:
    explicit TextAutoGenerateBlockCMarkSupportTest(QObject *parent = nullptr);
    ~TextAutoGenerateBlockCMarkSupportTest() override = default;

private Q_SLOTS:
    void shouldHighlightLiteralSearchText();
    void shouldNotHighlightWithoutSearchText();
    void shouldHighlightSearchTextInTable();
    void shouldKeepGreaterThanSign();
    void shouldKeepGreaterThanSign_data();
};
