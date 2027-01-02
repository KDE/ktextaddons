/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "textautogenerateprojectwidgettest.h"
#include "widgets/projects/textautogenerateprojectwidget.h"
#include <KIconButton>
#include <QFormLayout>
#include <QLineEdit>
#include <QSignalSpy>
#include <QTest>
QTEST_MAIN(TextAutoGenerateProjectWidgetTest)
using namespace Qt::Literals::StringLiterals;
TextAutoGenerateProjectWidgetTest::TextAutoGenerateProjectWidgetTest(QObject *parent)
    : QObject{parent}
{
}

void TextAutoGenerateProjectWidgetTest::shouldHaveDefaultValues()
{
    const TextAutoGenerateText::TextAutoGenerateProjectWidget w;
    auto mainLayout = w.findChild<QFormLayout *>(u"mainLayout"_s);
    QVERIFY(mainLayout);
    QCOMPARE(mainLayout->contentsMargins(), QMargins{});

    auto mName = w.findChild<QLineEdit *>(u"mName"_s);
    QVERIFY(mName);
    QVERIFY(mName->text().isEmpty());
    QVERIFY(mName->isClearButtonEnabled());
    QVERIFY(!mName->placeholderText().isEmpty());

    auto mIconName = w.findChild<KIconButton *>(u"mIconName"_s);
    QVERIFY(mIconName);
}

void TextAutoGenerateProjectWidgetTest::shouldKeepIdentifierWhenEditingProject()
{
    // GIVEN
    TextAutoGenerateText::TextAutoGenerateProjectWidget w;
    TextAutoGenerateText::TextAutoGenerateProject project;
    project.setIdentifier("project1");
    project.setName(u"name-project1"_s);
    project.setIconName(u"bla2"_s);
    w.setProject(project);

    auto mName = w.findChild<QLineEdit *>(u"mName"_s);
    QVERIFY(mName);
    QCOMPARE(mName->text(), u"name-project1"_s);
    auto mIconName = w.findChild<KIconButton *>(u"mIconName"_s);
    QVERIFY(mIconName);
    QCOMPARE(mIconName->icon(), u"bla2"_s);

    // WHEN
    mName->setText(u"  renamed  "_s);
    mIconName->setIcon(u"bla3"_s);

    // THEN
    const TextAutoGenerateText::TextAutoGenerateProject result = w.project();
    QCOMPARE(result.identifier(), "project1"_ba);
    QCOMPARE(result.name(), u"renamed"_s);
    QCOMPARE(result.iconName(), u"bla3"_s);
}

void TextAutoGenerateProjectWidgetTest::shouldEmitEnableOkButton()
{
    TextAutoGenerateText::TextAutoGenerateProjectWidget w;
    QSignalSpy enableOkButtonSpy(&w, &TextAutoGenerateText::TextAutoGenerateProjectWidget::enableOkButton);
    auto mName = w.findChild<QLineEdit *>(u"mName"_s);
    QVERIFY(mName);

    mName->setText(u"foo"_s);
    QCOMPARE(enableOkButtonSpy.count(), 1);
    QVERIFY(enableOkButtonSpy.at(0).at(0).toBool());

    // Whitespace only is not a name.
    mName->setText(u"   "_s);
    QCOMPARE(enableOkButtonSpy.count(), 2);
    QVERIFY(!enableOkButtonSpy.at(1).at(0).toBool());
}
#include "moc_textautogenerateprojectwidgettest.cpp"
