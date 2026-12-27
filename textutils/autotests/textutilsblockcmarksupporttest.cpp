/*
   SPDX-FileCopyrightText: 2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include "textutilsblockcmarksupporttest.h"

#include "cmark/textutilsblockcmarksupport.h"
#include "colors/textutilscolorsandmessageviewstyle.h"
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
    QTest::newRow("no-autolink") << u"<http://a.com> <a@b.com>"_s << u"<p>{<http://a.com> <a@b.com>}</p>\n"_s;
}

void TextUtilsBlockCMarkSupportTest::shouldConvertTextAroundLinks()
{
    QFETCH(QString, input);
    QFETCH(QString, output);
    MarkingBlockCMarkSupport support;
    int numberOfTextSearched = 0;
    QCOMPARE(support.convertMessageText(input, "uuid"_ba, {}, numberOfTextSearched, -1), output);
}

void TextUtilsBlockCMarkSupportTest::shouldConvertTables_data()
{
    QTest::addColumn<QString>("input");
    QTest::addColumn<QString>("output");

    const QColor borderColor = TextUtils::TextUtilsColorsAndMessageViewStyle::self().schemeView().foreground(KColorScheme::InactiveText).color();
    const QString begin =
        u"<table border=\"1\" cellspacing=\"0\" cellpadding=\"4\" style=\"border-collapse: collapse; border-style: solid; border-color: %1\">\n"_s.arg(
            borderColor.name());
    const QString end = u"</table>\n"_s;
    const QString header = u"<tr><th>{a}</th><th>{b}</th></tr>\n"_s;

    QTest::newRow("simple") << u"| a | b |\n|---|---|\n| c | d |"_s << begin + header + u"<tr><td>{c}</td><td>{d}</td></tr>\n"_s + end;
    QTest::newRow("header-only") << u"| a | b |\n|---|---|"_s << begin + header + end;
    QTest::newRow("no-outer-pipes") << u"a | b\n--- | ---\nc | d"_s << begin + header + u"<tr><td>{c}</td><td>{d}</td></tr>\n"_s + end;
    QTest::newRow("crlf") << u"| a | b |\r\n|---|---|\r\n| c | d |\r\n"_s << begin + header + u"<tr><td>{c}</td><td>{d}</td></tr>\n"_s + end;
    QTest::newRow("alignment") << u"| a | b | c | d |\n|:--|:-:|--:|---|\n| 1 | 2 | 3 | 4 |"_s
                               << begin + u"<tr><th align=\"left\">{a}</th><th align=\"center\">{b}</th><th align=\"right\">{c}</th><th>{d}</th></tr>\n"_s
            + u"<tr><td align=\"left\">{1}</td><td align=\"center\">{2}</td><td align=\"right\">{3}</td><td>{4}</td></tr>\n"_s + end;
    QTest::newRow("escaped-pipe") << u"| a | b |\n|---|---|\n| c \\| d | `e \\| f` |"_s
                                  << begin + header + u"<tr><td>{c | d}</td><td>{`e | f`}</td></tr>\n"_s + end;
    QTest::newRow("inlines") << u"| a | b |\n|---|---|\n| **c** ~d~ | [e](http://kde.org) f |"_s
                             << begin + header + u"<tr><td><strong>{c}</strong>{ }<s>{d}</s></td><td><a href=\"http://kde.org\">e</a>{ f}</td></tr>\n"_s + end;
    QTest::newRow("cells-looking-like-blocks") << u"| a | b |\n|---|---|\n| - | # c |"_s << begin + header + u"<tr><td>{-}</td><td>{# c}</td></tr>\n"_s + end;
    QTest::newRow("empty-cell") << u"| a | b |\n|---|---|\n|  | d |"_s << begin + header + u"<tr><td></td><td>{d}</td></tr>\n"_s + end;
    QTest::newRow("missing-and-extra-cells") << u"| a | b |\n|---|---|\n| c |\n| d | e | f |"_s
                                             << begin + header + u"<tr><td>{c}</td></tr>\n<tr><td>{d}</td><td>{e}</td></tr>\n"_s + end;
    QTest::newRow("between-paragraphs") << u"before\n\n| a | b |\n|---|---|\n\nafter"_s
                                        << u"<p>{before}</p>\n"_s + begin + header + end + u"<p>{after}</p>\n"_s;
    QTest::newRow("after-text") << u"before\n| a | b |\n|---|---|\n| c | d |"_s
                                << u"<p>{before}</p>\n"_s + begin + header + u"<tr><td>{c}</td><td>{d}</td></tr>\n"_s + end;
    QTest::newRow("after-several-lines") << u"x | y\n**before**\n| a | b |\n|---|---|\n\nafter"_s
                                         << u"<p>{x | y}<br />\n<strong>{before}</strong></p>\n"_s + begin + header + end + u"<p>{after}</p>\n"_s;
    QTest::newRow("after-text-in-list") << u"- c\n  | a | b |\n  |---|---|\n- d"_s
                                        << u"<ul>\n<li>{c}\n"_s + begin + header + end + u"</li>\n<li>{d}</li>\n</ul>\n"_s;
    QTest::newRow("after-text-in-quote") << u"> c\n> | a | b |\n> |---|---|"_s << u"<blockquote>\n<p>{c}</p>\n"_s + begin + header + end + u"</blockquote>\n"_s;
    QTest::newRow("before-thematic-break") << u"| a | b |\n|---|---|\n| c | d |\n---\nafter"_s
                                           << begin + header + u"<tr><td>{c}</td><td>{d}</td></tr>\n"_s + end + u"<hr />\n<p>{after}</p>\n"_s;
    QTest::newRow("before-equal-signs") << u"| a | b |\n|---|---|\n==="_s << begin + header + u"<tr><td>{===}</td></tr>\n"_s + end;
    QTest::newRow("setext-heading") << u"a | b\n---"_s << u"<h2>{a | b}</h2>\n"_s;
    QTest::newRow("in-quote") << u"> | a | b |\n> |---|---|"_s << u"<blockquote>\n"_s + begin + header + end + u"</blockquote>\n"_s;
    QTest::newRow("in-list") << u"- c\n\n  | a | b |\n  |---|---|"_s << u"<ul>\n<li>\n<p>{c}</p>\n"_s + begin + header + end + u"</li>\n</ul>\n"_s;
    QTest::newRow("in-code-block") << u"```\n| a | b |\n|---|---|\n```"_s << u"<p>{```| a | b |\n|---|---|\n```}</p>\n"_s;
    QTest::newRow("column-count-mismatch") << u"| a | b |\n|---|"_s << u"<p>{| a | b |}<br />\n{|---|}</p>\n"_s;
    QTest::newRow("invalid-delimiter") << u"| a | b |\n|---|-x-|"_s << u"<p>{| a | b |}<br />\n{|---|-x-|}</p>\n"_s;
    QTest::newRow("pipes-in-text") << u"a | b\nc | d"_s << u"<p>{a | b}<br />\n{c | d}</p>\n"_s;
}

void TextUtilsBlockCMarkSupportTest::shouldConvertTables()
{
    // GIVEN
    QFETCH(QString, input);
    QFETCH(QString, output);
    MarkingBlockCMarkSupport support;
    support.setAllowTables(true);
    int numberOfTextSearched = 0;

    // WHEN
    const QString result = support.convertMessageText(input, "uuid"_ba, {}, numberOfTextSearched, -1);

    // THEN
    QCOMPARE(result, output);
}

void TextUtilsBlockCMarkSupportTest::shouldKeepTablesAsTextByDefault()
{
    // GIVEN
    MarkingBlockCMarkSupport support;
    int numberOfTextSearched = 0;

    // WHEN
    const QString result = support.convertMessageText(u"| a |\n|---|"_s, "uuid"_ba, {}, numberOfTextSearched, -1);

    // THEN
    QVERIFY(!support.allowTables());
    QCOMPARE(result, u"<p>{| a |}<br />\n{|---|}</p>\n"_s);
}

#include "moc_textutilsblockcmarksupporttest.cpp"
