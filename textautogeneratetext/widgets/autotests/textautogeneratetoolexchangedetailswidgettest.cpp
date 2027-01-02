/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/
#include "textautogeneratetoolexchangedetailswidgettest.h"
#include "debug/textautogeneratejsonplaintexteditwidget.h"
#include "widgets/view/toolexchange/textautogeneratetoolexchangedetailswidget.h"
#include <QLabel>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QSplitter>
#include <QTest>
#include <QVBoxLayout>
QTEST_MAIN(TextAutoGenerateToolExchangeDetailsWidgetTest)
using namespace Qt::Literals::StringLiterals;
using TextAutoGenerateText::TextAutoGenerateToolExchange;
using TextAutoGenerateText::TextAutoGenerateToolExchangeDetailsWidget;

namespace
{
TextAutoGenerateToolExchange::ToolExchangeDetails
details(const QString &id, const QString &name, const QString &arguments, const QString &result, bool hasResult)
{
    TextAutoGenerateToolExchange::ToolExchangeDetails d;
    d.id = id;
    d.name = name;
    d.arguments = arguments;
    d.result = result;
    d.hasResult = hasResult;
    return d;
}
}

TextAutoGenerateToolExchangeDetailsWidgetTest::TextAutoGenerateToolExchangeDetailsWidgetTest(QObject *parent)
    : QObject{parent}
{
}

void TextAutoGenerateToolExchangeDetailsWidgetTest::shouldHaveDefaultValues()
{
    const TextAutoGenerateToolExchangeDetailsWidget w;
    auto mainLayout = w.findChild<QVBoxLayout *>(u"mainLayout"_s);
    QVERIFY(mainLayout);
    QCOMPARE(mainLayout->contentsMargins(), QMargins{});

    auto splitter = w.findChild<QSplitter *>(u"splitter"_s);
    QVERIFY(splitter);
    QVERIFY(!splitter->childrenCollapsible());

    auto mListWidget = w.findChild<QListWidget *>(u"mListWidget"_s);
    QVERIFY(mListWidget);
    QCOMPARE(mListWidget->count(), 0);

    auto mNameLabel = w.findChild<QLabel *>(u"mNameLabel"_s);
    QVERIFY(mNameLabel);
    QVERIFY(mNameLabel->text().isEmpty());

    auto mIdLabel = w.findChild<QLabel *>(u"mIdLabel"_s);
    QVERIFY(mIdLabel);
    QVERIFY(mIdLabel->text().isEmpty());

    auto mArgumentsEdit = w.findChild<TextAutoGenerateText::TextAutoGenerateJsonPlainTextEditWidget *>(u"mArgumentsEdit"_s);
    QVERIFY(mArgumentsEdit);

    auto mResultLabel = w.findChild<QLabel *>(u"mResultLabel"_s);
    QVERIFY(mResultLabel);
    QVERIFY(!mResultLabel->text().isEmpty());

    auto mResultEdit = w.findChild<QPlainTextEdit *>(u"mResultEdit"_s);
    QVERIFY(mResultEdit);
    QVERIFY(mResultEdit->isReadOnly());
    QVERIFY(mResultEdit->toPlainText().isEmpty());
}

void TextAutoGenerateToolExchangeDetailsWidgetTest::shouldShowDetails()
{
    TextAutoGenerateToolExchangeDetailsWidget w;
    auto mListWidget = w.findChild<QListWidget *>(u"mListWidget"_s);
    auto mNameLabel = w.findChild<QLabel *>(u"mNameLabel"_s);
    auto mIdLabel = w.findChild<QLabel *>(u"mIdLabel"_s);
    auto mArgumentsEdit = w.findChild<TextAutoGenerateText::TextAutoGenerateJsonPlainTextEditWidget *>(u"mArgumentsEdit"_s);
    auto mResultEdit = w.findChild<QPlainTextEdit *>(u"mResultEdit"_s);

    w.setToolExchangeDetails(
        {details(u"call_1"_s, u"weather"_s, u"{\n    \"city\": \"Paris\"\n}"_s, u"Sunny"_s, true), details(u"call_2"_s, u"weather"_s, u"{\n}"_s, {}, false)},
        1);
    QCOMPARE(mListWidget->count(), 2);
    QCOMPARE(mListWidget->item(0)->text(), u"1. weather"_s);
    QCOMPARE(mListWidget->item(1)->text(), u"2. weather"_s);
    QCOMPARE(mListWidget->currentRow(), 1);
    QCOMPARE(mNameLabel->text(), u"weather"_s);
    QCOMPARE(mIdLabel->text(), u"call_2"_s);
    QCOMPARE(mArgumentsEdit->toPlainText(), u"{\n}"_s);
    QVERIFY(!mResultEdit->toPlainText().isEmpty());

    mListWidget->setCurrentRow(0);
    QCOMPARE(mIdLabel->text(), u"call_1"_s);
    QCOMPARE(mArgumentsEdit->toPlainText(), u"{\n    \"city\": \"Paris\"\n}"_s);
    QCOMPARE(mResultEdit->toPlainText(), u"Sunny"_s);

    // Out of range index selects last tool
    w.setToolExchangeDetails({details(u"call_1"_s, u"time"_s, {}, u"10:00"_s, true)}, 5);
    QCOMPARE(mListWidget->count(), 1);
    QCOMPARE(mListWidget->currentRow(), 0);
    QCOMPARE(mNameLabel->text(), u"time"_s);

    w.setToolExchangeDetails({});
    QCOMPARE(mListWidget->count(), 0);
    QVERIFY(mNameLabel->text().isEmpty());
    QVERIFY(mResultEdit->toPlainText().isEmpty());
}

void TextAutoGenerateToolExchangeDetailsWidgetTest::shouldFormatResult()
{
    QCOMPARE(TextAutoGenerateToolExchangeDetailsWidget::formatResult(u"Sunny"_s), u"Sunny"_s);
    QCOMPARE(TextAutoGenerateToolExchangeDetailsWidget::formatResult(QString()), QString());
    QCOMPARE(TextAutoGenerateToolExchangeDetailsWidget::formatResult(uR"({"a":1})"_s), u"{\n    \"a\": 1\n}"_s);
    QCOMPARE(TextAutoGenerateToolExchangeDetailsWidget::formatResult(u"[1]"_s), u"[\n    1\n]"_s);
    // Invalid json is unchanged
    QCOMPARE(TextAutoGenerateToolExchangeDetailsWidget::formatResult(u"{a"_s), u"{a"_s);
}

#include "moc_textautogeneratetoolexchangedetailswidgettest.cpp"
