/*
  SPDX-FileCopyrightText: 2025-2026 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "textautogeneratetextlineeditattachmentwidgettest.h"
#include "widgets/common/textautogeneratetextlineeditattachmentclickablewidget.h"
#include "widgets/common/textautogeneratetextlineeditattachmentwidget.h"
#include <TextAddonsWidgets/TextAddonsWidgetFlowLayout>

#include <QStandardPaths>
#include <QTest>
using namespace Qt::Literals::StringLiterals;
QTEST_MAIN(TextAutoGenerateTextLineEditAttachmentWidgetTest)
TextAutoGenerateTextLineEditAttachmentWidgetTest::TextAutoGenerateTextLineEditAttachmentWidgetTest(QObject *parent)
    : QObject{parent}
{
    QStandardPaths::setTestModeEnabled(true);
}

void TextAutoGenerateTextLineEditAttachmentWidgetTest::shouldHaveDefaultValues()
{
    const TextAutoGenerateText::TextAutoGenerateTextLineEditAttachmentWidget w;

    auto mainLayout = w.findChild<TextAddonsWidgets::TextAddonsWidgetFlowLayout *>(u"mainLayout"_s);
    QVERIFY(mainLayout);
    QCOMPARE(w.contentsMargins(), QMargins{});

    // TODO
}

void TextAutoGenerateTextLineEditAttachmentWidgetTest::shouldBeHiddenWithoutAttachment()
{
    // GIVEN
    QWidget parent;
    TextAutoGenerateText::TextAutoGenerateTextLineEditAttachmentWidget w(&parent);
    QVERIFY(w.isHidden());

    // WHEN
    w.addAttachments({u"/a.txt"_s, u"/b.txt"_s});

    // THEN
    QVERIFY(!w.isHidden());

    // WHEN
    const auto attachments = w.findChildren<TextAutoGenerateText::TextAutoGenerateTextLineEditAttachmentClickableWidget *>();
    QCOMPARE(attachments.count(), 2);
    Q_EMIT attachments.at(0)->remove(u"/a.txt"_s);

    // THEN
    QVERIFY(!w.isHidden());

    // WHEN
    Q_EMIT attachments.at(1)->remove(u"/b.txt"_s);

    // THEN
    QVERIFY(w.isHidden());

    // WHEN
    w.addAttachment(u"/a.txt"_s);
    w.clear();

    // THEN
    QVERIFY(w.isHidden());
}

#include "moc_textautogeneratetextlineeditattachmentwidgettest.cpp"
