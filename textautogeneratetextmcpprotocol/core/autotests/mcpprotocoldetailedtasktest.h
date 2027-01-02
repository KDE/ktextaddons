/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <QObject>

class McpProtocolDetailedTaskTest : public QObject
{
    Q_OBJECT
public:
    explicit McpProtocolDetailedTaskTest(QObject *parent = nullptr);
    ~McpProtocolDetailedTaskTest() override = default;

private Q_SLOTS:
    void shouldHaveDefaultValues();
    void shouldParseWorkingTask();
    void shouldParseCompletedTask();
    void shouldParseFailedTask();
    void shouldParseInputRequiredTask();
    void shouldRejectMissingRequiredFields();
    void shouldConvertToJson();
};
