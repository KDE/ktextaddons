/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <QObject>

class GenericNetworkReplyTest : public QObject
{
    Q_OBJECT
public:
    explicit GenericNetworkReplyTest(QObject *parent = nullptr);
    ~GenericNetworkReplyTest() override = default;

private Q_SLOTS:
    void shouldReportServerError_data();
    void shouldReportServerError();
    void shouldNotReportCanceledRequest();
    void shouldReadStreamedContent();
};
