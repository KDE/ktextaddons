/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <QObject>

class McpProtocolServerCommandLineParserTest : public QObject
{
    Q_OBJECT
public:
    explicit McpProtocolServerCommandLineParserTest(QObject *parent = nullptr);
    ~McpProtocolServerCommandLineParserTest() override = default;

private Q_SLOTS:
    void shouldHaveCommandLineNames();
    void shouldHaveDefaultValues();
    void shouldAddToolsOptionsOnly();
    void shouldDetectToolsOption_data();
    void shouldDetectToolsOption();
    void shouldReadOptionalOptions();
};
