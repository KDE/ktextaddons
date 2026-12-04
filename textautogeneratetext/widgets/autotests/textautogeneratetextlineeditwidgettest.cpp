/*
  SPDX-FileCopyrightText: 2025-2026 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "textautogeneratetextlineeditwidgettest.h"

#include "widgets/common/textautogeneratetextlineedit.h"
#include "widgets/common/textautogeneratetextlineeditattachmentwidget.h"
#include "widgets/common/textautogeneratetextlineeditwidget.h"
#include "widgets/common/textautogeneratetextthinkinglevelcombobox.h"
#include "widgets/toolswidget/textautogeneratetoolswidget.h"

#include <QHBoxLayout>
#include <QStandardPaths>
#include <QTest>
#include <QToolButton>
using namespace Qt::Literals::StringLiterals;
QTEST_MAIN(TextAutoGenerateTextLineEditWidgetTest)
TextAutoGenerateTextLineEditWidgetTest::TextAutoGenerateTextLineEditWidgetTest(QObject *parent)
    : QObject{parent}
{
    QStandardPaths::setTestModeEnabled(true);
}

void TextAutoGenerateTextLineEditWidgetTest::shouldHaveDefaultValues()
{
    const TextAutoGenerateText::TextAutoGenerateTextLineEditWidget w(nullptr);

    auto topLayout = w.findChild<QVBoxLayout *>(u"topLayout"_s);
    QVERIFY(topLayout);
    // SpeechToTextToolButtonWidget has its own "mainLayout": look it up in topLayout
    auto mainLayout = topLayout->findChild<QHBoxLayout *>(u"mainLayout"_s, Qt::FindDirectChildrenOnly);
    QVERIFY(mainLayout);
    QCOMPARE(mainLayout->contentsMargins(), QMargins{});
    QCOMPARE(mainLayout->spacing(), 0);

    auto mTextAutoGenerateTextLineEdit = w.findChild<TextAutoGenerateText::TextAutoGenerateTextLineEdit *>(u"mTextAutoGenerateTextLineEdit"_s);
    QVERIFY(mTextAutoGenerateTextLineEdit);

    auto mTextAutoGenerateToolsWidget = w.findChild<TextAutoGenerateText::TextAutoGenerateToolsWidget *>(u"mTextAutoGenerateToolsWidget"_s);
    QVERIFY(mTextAutoGenerateToolsWidget);

    auto mTextLineEditAttachmentWidget = w.findChild<TextAutoGenerateText::TextAutoGenerateTextLineEditAttachmentWidget *>(u"mTextLineEditAttachmentWidget"_s);
    QVERIFY(mTextLineEditAttachmentWidget);

    auto mSendMessage = w.findChild<QToolButton *>(u"mSendMessage"_s);
    QVERIFY(mSendMessage);
    QVERIFY(mSendMessage->text().isEmpty());
    QVERIFY(!mSendMessage->isEnabled());
    QVERIFY(!mSendMessage->toolTip().isEmpty());

    auto mAttachFile = w.findChild<QToolButton *>(u"mAttachFile"_s);
    QVERIFY(mAttachFile);
    QVERIFY(mAttachFile->text().isEmpty());
    // QVERIFY(!mAttachFile->isEnabled());
    QVERIFY(!mAttachFile->toolTip().isEmpty());

    auto mConfigureTools = w.findChild<QToolButton *>(u"mConfigureTools"_s);
    QVERIFY(mConfigureTools);
    QVERIFY(mConfigureTools->text().isEmpty());
    QVERIFY(!mConfigureTools->toolTip().isEmpty());
    QVERIFY(mConfigureTools->isCheckable());

    auto mThinkingLevel = w.findChild<TextAutoGenerateText::TextAutoGenerateTextThinkingLevelComboBox *>(u"mThinkingLevel"_s);
    QVERIFY(mThinkingLevel);
    QCOMPARE(mThinkingLevel->count(), 0);
    QVERIFY(mThinkingLevel->isHidden());
    QVERIFY(!mThinkingLevel->toolTip().isEmpty());

    auto mSpeechToTextButton = w.findChild<QWidget *>(u"mSpeechToTextButton"_s);
    QVERIFY(mSpeechToTextButton);
}

void TextAutoGenerateTextLineEditWidgetTest::shouldEnableButton()
{
    const TextAutoGenerateText::TextAutoGenerateTextLineEditWidget w(nullptr);
    auto mTextAutoGenerateTextLineEdit = w.findChild<TextAutoGenerateText::TextAutoGenerateTextLineEdit *>(u"mTextAutoGenerateTextLineEdit"_s);
    QVERIFY(mTextAutoGenerateTextLineEdit);

    auto mSendMessage = w.findChild<QToolButton *>(u"mSendMessage"_s);
    QVERIFY(mSendMessage);
    QVERIFY(!mSendMessage->isEnabled());

    mTextAutoGenerateTextLineEdit->setText(u"foo"_s);
    QVERIFY(mSendMessage->isEnabled());

    mTextAutoGenerateTextLineEdit->clear();
    QVERIFY(!mSendMessage->isEnabled());
}

#include "moc_textautogeneratetextlineeditwidgettest.cpp"
