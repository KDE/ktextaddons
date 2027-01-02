/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/
#include "textautogeneratetoolexchangedetailsdialogtest.h"
#include "widgets/view/toolexchange/textautogeneratetoolexchangedetailsdialog.h"
#include "widgets/view/toolexchange/textautogeneratetoolexchangedetailswidget.h"
#include <QDialogButtonBox>
#include <QStandardPaths>
#include <QTest>
#include <QVBoxLayout>
QTEST_MAIN(TextAutoGenerateToolExchangeDetailsDialogTest)
using namespace Qt::Literals::StringLiterals;
TextAutoGenerateToolExchangeDetailsDialogTest::TextAutoGenerateToolExchangeDetailsDialogTest(QObject *parent)
    : QObject{parent}
{
    QStandardPaths::setTestModeEnabled(true);
}

void TextAutoGenerateToolExchangeDetailsDialogTest::shouldHaveDefaultValues()
{
    const TextAutoGenerateText::TextAutoGenerateToolExchangeDetailsDialog d;
    QVERIFY(!d.windowTitle().isEmpty());

    auto mainLayout = d.findChild<QVBoxLayout *>(u"mainLayout"_s);
    QVERIFY(mainLayout);

    auto mToolExchangeDetailsWidget = d.findChild<TextAutoGenerateText::TextAutoGenerateToolExchangeDetailsWidget *>(u"mToolExchangeDetailsWidget"_s);
    QVERIFY(mToolExchangeDetailsWidget);

    auto button = d.findChild<QDialogButtonBox *>(u"button"_s);
    QVERIFY(button);
    QCOMPARE(button->standardButtons(), QDialogButtonBox::Close);
}

#include "moc_textautogeneratetoolexchangedetailsdialogtest.cpp"
