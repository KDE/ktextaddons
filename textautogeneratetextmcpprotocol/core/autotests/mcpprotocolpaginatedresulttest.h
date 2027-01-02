/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <QObject>

class McpProtocolPaginatedResultTest : public QObject
{
    Q_OBJECT
public:
    explicit McpProtocolPaginatedResultTest(QObject *parent = nullptr);
    ~McpProtocolPaginatedResultTest() override = default;

private Q_SLOTS:
    void shouldHaveDefaultValues();
    void shouldParseNextCursor_data();
    void shouldParseNextCursor();
};
