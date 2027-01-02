/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <QObject>

class McpServerTest : public QObject
{
    Q_OBJECT
public:
    explicit McpServerTest(QObject *parent = nullptr);
    ~McpServerTest() override = default;
private Q_SLOTS:
    void shouldCompareServers();
    void shouldHaveDefaultValues();
    void shouldVerifyValidValue();
    void verifyConvertServerTypeToString();
    void verifyConvertServerTypeFromString();
    void shouldFilterTools();
    void shouldLoadSaveAllowedTools();
    void shouldLoadSaveConfigModule();
};
