/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "ollamacloudsettingstest.h"
#include "ollamacloudsettings.h"
#include <QStandardPaths>
#include <QTest>
QTEST_GUILESS_MAIN(OllamaCloudSettingsTest)

OllamaCloudSettingsTest::OllamaCloudSettingsTest(QObject *parent)
    : QObject{parent}
{
    QStandardPaths::setTestModeEnabled(true);
}

void OllamaCloudSettingsTest::shouldHaveDefaultValues()
{
    const OllamaCloudSettings settings;
    QVERIFY(settings.currentModel().isEmpty());
    QVERIFY(settings.displayName().isEmpty());
}

#include "moc_ollamacloudsettingstest.cpp"
