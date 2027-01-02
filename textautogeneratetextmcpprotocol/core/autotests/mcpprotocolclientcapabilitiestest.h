/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <QObject>

class McpProtocolClientCapabilitiesTest : public QObject
{
    Q_OBJECT
public:
    explicit McpProtocolClientCapabilitiesTest(QObject *parent = nullptr);
    ~McpProtocolClientCapabilitiesTest() override = default;

private Q_SLOTS:
    void shouldhaveDefaultValues();
    void shouldConvertExtensions();
};
