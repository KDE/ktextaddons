/*
  SPDX-FileCopyrightText: 2025-2026 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <QObject>

class GenericNetworkServerInfoTest : public QObject
{
    Q_OBJECT
public:
    explicit GenericNetworkServerInfoTest(QObject *parent = nullptr);
    ~GenericNetworkServerInfoTest() override = default;

private Q_SLOTS:
    void shouldConvertPluginNetworkTypeFromString();
    void shouldCheckApiUrl();
    void shouldChatCompletionPath();
    void shouldDefinePluginName();
    void shouldDefineLimitations();
    void shouldResponsesPath();
    void shouldDefineDefaultModels();
    void shouldDefineModelSupportsTools();
    void shouldContainDeepSeekInSupportedServers();
    void shouldConvertThinkingLevel();
    void shouldTranslateThinkingLevel();
    void shouldOrderThinkingLevel();
    void shouldDefineThinkingLevelList();
    void shouldGenerateThinkingJson_data();
    void shouldGenerateThinkingJson();
    void shouldGenerateThinkingResponsesJson_data();
    void shouldGenerateThinkingResponsesJson();
    void shouldCheckThinkingLevelSupported();
    void shouldReturnTemperature_data();
    void shouldReturnTemperature();
};
