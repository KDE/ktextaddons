/*
  SPDX-FileCopyrightText: 2023-2026 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "voskengineutilstest.h"

#include "voskengineutils.h"
#include <KConfigGroup>
#include <KSharedConfig>
#include <QDir>
#include <QStandardPaths>
#include <QTest>
#include <kconfig_version.h>

using namespace Qt::Literals::StringLiterals;

QTEST_GUILESS_MAIN(VoskEngineUtilsTest)
VoskEngineUtilsTest::VoskEngineUtilsTest(QObject *parent)
    : QObject{parent}
{
    QStandardPaths::setTestModeEnabled(true);
}

void VoskEngineUtilsTest::shouldDefineStoragePath()
{
    QCOMPARE(VoskEngineUtils::storageLanguagePath(), QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + u"/vosk-speechtotext"_s);
}

void VoskEngineUtilsTest::shouldDefineRepositoryPath()
{
    QCOMPARE(VoskEngineUtils::defaultVoskRepository(), u"https://alphacephei.com/vosk/models/model-list.json"_s);
}

void VoskEngineUtilsTest::shouldVerifyLanguageInstalledStruct()
{
    const VoskEngineUtils::LanguageInstalled info;
    QVERIFY(!info.isValid());
    QVERIFY(info.absoluteLanguageModelPath.isEmpty());
    QVERIFY(info.name.isEmpty());
    QVERIFY(info.url.isEmpty());
    QVERIFY(info.versionStr.isEmpty());
}

void VoskEngineUtilsTest::shouldSaveLoadLanguageInstalled()
{
    VoskEngineUtils::LanguageInstalled info;
    info.absoluteLanguageModelPath = u"absolute path"_s;
    info.name = u"Name1"_s;
    info.url = u"https://foo.bla.com"_s;
    info.versionStr = u"version"_s;
    const QString pathTest = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    QVERIFY(VoskEngineUtils::createInstalledLanguageInfo(pathTest, info));

    const VoskEngineUtils::LanguageInstalled loadInfo = VoskEngineUtils::loadInstalledLanguageInfo(pathTest);
    QCOMPARE(loadInfo, info);
}

void VoskEngineUtilsTest::shouldSaveLoadActiveLanguage()
{
    KConfigGroup myGroup(KSharedConfig::openConfig(), VoskEngineUtils::groupName());
    myGroup.deleteEntry(VoskEngineUtils::activeLanguageKey());
#if KCONFIG_VERSION >= QT_VERSION_CHECK(6, 33, 0)
    myGroup.syncNow();
#else
    myGroup.sync();
#endif
    QCOMPARE(VoskEngineUtils::loadActiveLanguage(), VoskEngineUtils::defaultLanguage());

    const QString name = u"vosk-model-small-fr-0.22"_s;
    VoskEngineUtils::saveActiveLanguage(name);
    QCOMPARE(VoskEngineUtils::loadActiveLanguage(), name);

    // An empty language removes the stored one.
    VoskEngineUtils::saveActiveLanguage({});
    QVERIFY(!myGroup.hasKey(VoskEngineUtils::activeLanguageKey()));
    QCOMPARE(VoskEngineUtils::loadActiveLanguage(), VoskEngineUtils::defaultLanguage());
}

void VoskEngineUtilsTest::shouldResolveActiveLanguageModelPath()
{
    const QString name = u"vosk-model-small-fr-0.22"_s;
    const QString modelPath = VoskEngineUtils::storageLanguagePath() + u'/' + name;
    QVERIFY(QDir().mkpath(modelPath));

    VoskEngineUtils::LanguageInstalled info;
    info.absoluteLanguageModelPath = modelPath;
    info.name = name;
    info.versionStr = u"0.22"_s;
    QVERIFY(VoskEngineUtils::createInstalledLanguageInfo(modelPath, info));

    VoskEngineUtils::saveActiveLanguage(name);
    QCOMPARE(VoskEngineUtils::activeLanguageModelPath(), modelPath);

    // A language which is not installed must not be handed over to vosk.
    VoskEngineUtils::saveActiveLanguage(u"vosk-model-not-installed"_s);
    QVERIFY(VoskEngineUtils::activeLanguageModelPath().isEmpty());

    // A model removed behind our back must not be handed over to vosk either.
    VoskEngineUtils::saveActiveLanguage(name);
    QVERIFY(QDir(modelPath).removeRecursively());
    QVERIFY(VoskEngineUtils::activeLanguageModelPath().isEmpty());

    VoskEngineUtils::saveActiveLanguage({});
}

#include "moc_voskengineutilstest.cpp"
