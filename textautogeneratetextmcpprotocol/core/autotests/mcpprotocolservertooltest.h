/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <QObject>

class McpProtocolServerToolTest : public QObject
{
    Q_OBJECT
public:
    explicit McpProtocolServerToolTest(QObject *parent = nullptr);
    ~McpProtocolServerToolTest() override = default;

private Q_SLOTS:
    void shouldCreateSchemaProperty();
    void shouldCreateSchemaEnumProperty();
    void shouldCreateSchemaArrayProperty();
    void shouldCreateToolWithAnnotations();
    void shouldCreateAnnotations_data();
    void shouldCreateAnnotations();
};
