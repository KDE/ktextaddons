/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <QObject>

class McpProtocolDiscoverRequestTest : public QObject
{
    Q_OBJECT
public:
    explicit McpProtocolDiscoverRequestTest(QObject *parent = nullptr);
    ~McpProtocolDiscoverRequestTest() override = default;

private Q_SLOTS:
    void shouldHaveDefaultValues();
    void shouldConvertJson();
    void shouldRejectMissingRequiredFields();
};
