/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <QObject>

class McpInstalledServersTest : public QObject
{
    Q_OBJECT
public:
    explicit McpInstalledServersTest(QObject *parent = nullptr);
    ~McpInstalledServersTest() override = default;

private Q_SLOTS:
    void shouldLoadHttpServer();
    void shouldLoadStdioServer();
    void shouldRejectInvalidFiles();
    void shouldLoadDirectory();
};
