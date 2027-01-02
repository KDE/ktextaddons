/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <QObject>

class McpProtocolSseParserTest : public QObject
{
    Q_OBJECT
public:
    explicit McpProtocolSseParserTest(QObject *parent = nullptr);
    ~McpProtocolSseParserTest() override = default;

private Q_SLOTS:
    void shouldParseEvents();
    void shouldParseSplitChunks();
    void shouldParseMultiLineData();
    void shouldIgnoreComments();
    void shouldSupportCrLf();
    void shouldParseRetry();
    void shouldKeepLastEventIdWhenConnectionIsReset();
};
