/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <QObject>

class McpProtocolCallToolResultTest : public QObject
{
    Q_OBJECT
public:
    explicit McpProtocolCallToolResultTest(QObject *parent = nullptr);
    ~McpProtocolCallToolResultTest() override = default;

private Q_SLOTS:
    void shouldHaveDefaultValues();
    void shouldConvertJson();
    void shouldIgnoreUnknownContent();
    void shouldRejectMissingRequiredFields();
    void shouldIgnoreInvalidContent();
};
