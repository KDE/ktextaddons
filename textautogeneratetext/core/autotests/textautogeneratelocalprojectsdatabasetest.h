/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <QObject>

class TextAutoGenerateLocalProjectsDatabaseTest : public QObject
{
    Q_OBJECT
public:
    explicit TextAutoGenerateLocalProjectsDatabaseTest(QObject *parent = nullptr);
    ~TextAutoGenerateLocalProjectsDatabaseTest() override = default;

private Q_SLOTS:
    void initTestCase();
    void shouldDefaultValues();
    void shouldVerifyDbFileName();
    void shouldStoreProjects();
    void shouldLoadProjects();
    void shouldDeleteProjects();
};
