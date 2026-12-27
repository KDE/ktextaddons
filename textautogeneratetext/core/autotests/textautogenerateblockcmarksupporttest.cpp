/*
  SPDX-FileCopyrightText: 2026 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "textautogenerateblockcmarksupporttest.h"
#include "core/textautogenerateblockcmarksupport.h"

#include <QTest>

using namespace Qt::Literals::StringLiterals;

QTEST_GUILESS_MAIN(TextAutoGenerateBlockCMarkSupportTest)

TextAutoGenerateBlockCMarkSupportTest::TextAutoGenerateBlockCMarkSupportTest(QObject *parent)
    : QObject{parent}
{
}

void TextAutoGenerateBlockCMarkSupportTest::shouldHighlightLiteralSearchText()
{
    TextAutoGenerateText::TextAutoGenerateBlockCMarkSupport support;
    int numberOfTextSearched = 0;
    const QString sourceText = u"A.B"_s;
    const QString searchText = u"."_s;

    const QString converted = support.convertMessageText(sourceText, "uuid"_ba, searchText, numberOfTextSearched, -1);

    QCOMPARE(numberOfTextSearched, 1);
    QVERIFY(converted.contains(u'A'));
    QVERIFY(converted.contains(u'B'));
}

void TextAutoGenerateBlockCMarkSupportTest::shouldNotHighlightWithoutSearchText()
{
    TextAutoGenerateText::TextAutoGenerateBlockCMarkSupport support;
    int numberOfTextSearched = 0;
    // Long enough that a spurious highlight lands inside the string rather than being clamped away.
    const QString sourceText = u"Some answer text long enough to be a realistic paragraph of a generated reply."_s;

    const QString converted = support.convertMessageText(sourceText, "uuid"_ba, QString(), numberOfTextSearched, -1);

    QCOMPARE(numberOfTextSearched, 0);
    QVERIFY(!converted.contains(u"<a "_s));
    QVERIFY(converted.contains(sourceText));
}

void TextAutoGenerateBlockCMarkSupportTest::shouldHighlightSearchTextInTable()
{
    // GIVEN
    TextAutoGenerateText::TextAutoGenerateBlockCMarkSupport support;
    int numberOfTextSearched = 0;
    const QString sourceText = u"| name | state |\n|---|---|\n| foo | bar foo |"_s;

    // WHEN
    const QString converted = support.convertMessageText(sourceText, "uuid"_ba, u"foo"_s, numberOfTextSearched, -1);

    // THEN
    QCOMPARE(numberOfTextSearched, 2);
    QCOMPARE(converted.count("<td>"_L1), 2);
    QVERIFY(converted.contains(">foo</a></td>"_L1));
}

void TextAutoGenerateBlockCMarkSupportTest::shouldKeepGreaterThanSign_data()
{
    QTest::addColumn<QString>("input");
    QTest::addColumn<QString>("expected");

    QTest::newRow("table-cell") << u"| a | b |\n|---|---|\n| > 5 ms | >= 3 |"_s << u"<td>&gt; 5 ms</td><td>&gt;= 3</td>"_s;
    QTest::newRow("strong") << u"**> 5** ms"_s << u"<strong>&gt; 5</strong> ms"_s;
    QTest::newRow("escaped") << u"\\> 5 ms"_s << u"<p>&gt; 5 ms</p>"_s;
    QTest::newRow("quote") << u"> a"_s << u"<blockquote>\n<p>a</p>\n</blockquote>"_s;
}

void TextAutoGenerateBlockCMarkSupportTest::shouldKeepGreaterThanSign()
{
    // GIVEN
    QFETCH(QString, input);
    QFETCH(QString, expected);
    TextAutoGenerateText::TextAutoGenerateBlockCMarkSupport support;
    int numberOfTextSearched = 0;

    // WHEN
    const QString converted = support.convertMessageText(input, "uuid"_ba, {}, numberOfTextSearched, -1);

    // THEN
    QVERIFY2(converted.contains(expected), qPrintable(converted));
}

#include "moc_textautogenerateblockcmarksupporttest.cpp"
