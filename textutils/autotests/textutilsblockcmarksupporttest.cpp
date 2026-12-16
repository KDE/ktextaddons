/*
   SPDX-FileCopyrightText: 2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include "textutilsblockcmarksupporttest.h"

#include "cmark/textutilsblockcmarksupport.h"
#include <QTest>

using namespace Qt::Literals::StringLiterals;
QTEST_GUILESS_MAIN(TextUtilsBlockCMarkSupportTest)

namespace
{
// Wraps each chunk handed to addHighlighter, so the test can see which text was converted.
class MarkingBlockCMarkSupport : public TextUtils::TextUtilsBlockCMarkSupport
{
protected:
    QString addHighlighter(const QString &str,
                           [[maybe_unused]] const QString &language,
                           [[maybe_unused]] const QString &searchText,
                           [[maybe_unused]] const QByteArray &uuid,
                           [[maybe_unused]] int &blockCodeIndex,
                           [[maybe_unused]] int &numberOfTextSearched,
                           [[maybe_unused]] int hightLightStringIndex) override
    {
        return u'{' + str + u'}';
    }
};
}

TextUtilsBlockCMarkSupportTest::TextUtilsBlockCMarkSupportTest(QObject *parent)
    : QObject{parent}
{
}

void TextUtilsBlockCMarkSupportTest::shouldConvertTextAroundLinks_data()
{
    QTest::addColumn<QString>("input");
    QTest::addColumn<QString>("output");

    QTest::newRow("text") << u"foo"_s << u"<p>{foo}</p>\n"_s;
    QTest::newRow("link") << u"[a](http://www.kde.org)"_s << u"<p><a href=\"http://www.kde.org\">a</a></p>\n"_s;
    QTest::newRow("text-after-link") << u"[a](http://www.kde.org) foo"_s << u"<p><a href=\"http://www.kde.org\">a</a>{ foo}</p>\n"_s;
    QTest::newRow("text-between-links") << u"bla [a](http://www.kde.org) foo [b](http://www.kde.org/b) bar"_s
                                        << u"<p>{bla }<a href=\"http://www.kde.org\">a</a>{ foo }<a href=\"http://www.kde.org/b\">b</a>{ bar}</p>\n"_s;
    QTest::newRow("url-tilde") << u"https://example.org/a~b~c"_s << u"<p>{https://example.org/a~b~c}</p>\n"_s;
    QTest::newRow("url-tilde-after-slash") << u"see http://a.com/~x and c~ d"_s << u"<p>{see http://a.com/~x and c~ d}</p>\n"_s;
    QTest::newRow("strikeout-before-newline") << u"~a~ x\n~b~ [~c\nd~](http://k.org)"_s
                                              << u"<p><s>{a}</s>{ x}<br />\n<s>{b}</s>{ }<a href=\"http://k.org\">~c<br />\n{d~}</a></p>\n"_s;
    QTest::newRow("strikeout-across-lines") << u"~a\nb~c~"_s << u"<p>{~a}<br />\n{b}<s>{c}</s></p>\n"_s;
    QTest::newRow("strikeout-tilde-runs-2-2") << u"~~a~~"_s << u"<p><s>{a}</s></p>\n"_s;
    QTest::newRow("strikeout-tilde-runs-2-1") << u"~~a~"_s << u"<p>{~}<s>{a}</s></p>\n"_s;
    QTest::newRow("strikeout-tilde-runs-1-2") << u"~a~~"_s << u"<p><s>{a}</s>{~}</p>\n"_s;
    QTest::newRow("strikeout-tilde-runs-3-3") << u"x ~~~a~~~"_s << u"<p>{x ~}<s>{a}</s>{~}</p>\n"_s;
    QTest::newRow("strikeout-tilde-runs-1-2-1") << u"~a~~b~"_s << u"<p><s>{a}</s><s>{b}</s></p>\n"_s;
    QTest::newRow("strikeout-with-spaces") << u"x~ and y~ a ~ b ~ c"_s << u"<p>{x}<s>{ and y}</s>{ a }<s>{ b }</s>{ c}</p>\n"_s;
    QTest::newRow("strikeout-space-after-opener") << u"~ a~"_s << u"<p><s>{ a}</s></p>\n"_s;
    QTest::newRow("strikeout-intraword") << u"~foo~bar"_s << u"<p><s>{foo}</s>{bar}</p>\n"_s;
    QTest::newRow("strikeout-around-url") << u"~a~ http://a.com/~x"_s << u"<p><s>{a}</s>{ http://a.com/~x}</p>\n"_s;
    QTest::newRow("strikeout-ending-in-url") << u"~http://a.com~"_s << u"<p><s>{http://a.com}</s></p>\n"_s;
    QTest::newRow("strikeout-ending-inside-url") << u"~http://a.com/x~y~"_s << u"<p><s>{http://a.com/x}</s>{y~}</p>\n"_s;
    QTest::newRow("strikeout-after-url") << u"http://a.com/x~ and y~"_s << u"<p>{http://a.com/x}<s>{ and y}</s></p>\n"_s;
    QTest::newRow("strikeout-between-urls") << u"(http://a.com)~b~ and http://a.com,~b~"_s << u"<p>{(http://a.com)~b}<s>{ and http://a.com,}</s>{b~}</p>\n"_s;
    QTest::newRow("strikeout-in-link-label") << u"[~a~](http://kde.org)"_s << u"<p><a href=\"http://kde.org\"><s>{a}</s></a></p>\n"_s;
    QTest::newRow("strikeout-before-url") << u"~a~(http://kde.org)"_s << u"<p><s>{a}</s>{(http://kde.org)}</p>\n"_s;
    QTest::newRow("strikeout-after-link") << u"[a](http://kde.org)~b~"_s << u"<p><a href=\"http://kde.org\">a</a><s>{b}</s></p>\n"_s;
    QTest::newRow("strikeout-after-code") << u"`http://x`~a~"_s << u"<p>{`http://x`}<s>{a}</s></p>\n"_s;
    QTest::newRow("strikeout-after-autolink") << u"<http://a.com>~b~"_s << u"<p><a href=\"http://a.com\">http://a.com</a><s>{b}</s></p>\n"_s;
}

void TextUtilsBlockCMarkSupportTest::shouldConvertTextAroundLinks()
{
    QFETCH(QString, input);
    QFETCH(QString, output);
    MarkingBlockCMarkSupport support;
    int numberOfTextSearched = 0;
    QCOMPARE(support.convertMessageText(input, "uuid"_ba, {}, numberOfTextSearched, -1), output);
}

#include "moc_textutilsblockcmarksupporttest.cpp"
