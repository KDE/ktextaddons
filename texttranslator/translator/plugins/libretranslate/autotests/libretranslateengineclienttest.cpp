/*
  SPDX-FileCopyrightText: 2022-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "libretranslateengineclienttest.h"

#include "../libretranslateengineclient.h"
#include "../libretranslateengineutil.h"
#include "../libretranslatelanguagesjob.h"
#include <KConfigGroup>
#include <KSharedConfig>
#include <QStandardPaths>
#include <QTest>
#include <TextTranslator/TranslatorEnginePlugin>
#include <memory>
QTEST_MAIN(LibreTranslateEngineClientTest)

using namespace Qt::Literals::StringLiterals;
LibreTranslateEngineClientTest::LibreTranslateEngineClientTest(QObject *parent)
    : QObject{parent}
{
    QStandardPaths::setTestModeEnabled(true);
    // Avoid DNS lookup and real network access when the client fetches the languages list
    KConfigGroup myGroup(KSharedConfig::openConfig(), LibreTranslateEngineUtil::groupName());
    myGroup.writeEntry(LibreTranslateEngineUtil::serverUrlKey(), u"http://127.0.0.1:1"_s);
}

void LibreTranslateEngineClientTest::shouldHaveDefaultValues()
{
    LibreTranslateEngineClient client;
    QCOMPARE(client.name(), u"libretranslate"_s);
    std::unique_ptr<TextTranslator::TranslatorEnginePlugin> plugin{client.createTranslator()};
    QVERIFY(plugin);
    QVERIFY(!client.translatedName().isEmpty());
    QVERIFY(!client.supportedFromLanguages().isEmpty());
    QVERIFY(!client.supportedToLanguages().isEmpty());
    QVERIFY(client.hasConfigurationDialog());
    // Don't read the api key from the real wallet
    plugin.reset();
    // LSAN reports a request still running at exit as a leak
    QTRY_VERIFY(client.findChildren<LibreTranslateLanguagesJob *>().isEmpty());
}

#include "moc_libretranslateengineclienttest.cpp"
