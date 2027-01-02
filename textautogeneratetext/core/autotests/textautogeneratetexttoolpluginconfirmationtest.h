/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <QObject>

class TextAutoGenerateTextToolPluginConfirmationTest : public QObject
{
    Q_OBJECT
public:
    explicit TextAutoGenerateTextToolPluginConfirmationTest(QObject *parent = nullptr);
    ~TextAutoGenerateTextToolPluginConfirmationTest() override = default;

private Q_SLOTS:
    void init();
    void shouldNotNeedConfirmationWithoutHandler();
    void shouldNeedConfirmationDependingOnRisk();
    void shouldCallHandler();
    void shouldJoinArgumentsInDefaultConfirmationDetails();
    void shouldUsePluginConfirmationDetails();
    void shouldDeny();
    void shouldAlwaysAllowWriteTool();
    void shouldNotAlwaysAllowExecuteTool();
    void shouldNotCallCallbackWhenContextIsDestroyed();
};
