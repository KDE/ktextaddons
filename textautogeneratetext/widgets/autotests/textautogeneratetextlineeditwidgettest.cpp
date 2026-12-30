/*
  SPDX-FileCopyrightText: 2025-2026 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "textautogeneratetextlineeditwidgettest.h"

#include "core/textautogeneratemanager.h"
#include "core/textautogeneratemessage.h"
#include "widgets/common/textautogeneratetextlineedit.h"
#include "widgets/common/textautogeneratetextlineeditattachmentwidget.h"
#include "widgets/common/textautogeneratetextlineeditwidget.h"
#include "widgets/common/textautogeneratetextsendbutton.h"
#include "widgets/common/textautogeneratetextthinkinglevelcombobox.h"
#include "widgets/toolswidget/textautogeneratetoolswidget.h"

#include <QHBoxLayout>
#include <QMouseEvent>
#include <QSignalSpy>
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
    auto mButtonsWidget = w.findChild<QWidget *>(u"mButtonsWidget"_s);
    QVERIFY(mButtonsWidget);
    // SpeechToTextToolButtonWidget has its own "mainLayout"
    auto mainLayout = mButtonsWidget->findChild<QHBoxLayout *>(u"mainLayout"_s, Qt::FindDirectChildrenOnly);
    QVERIFY(mainLayout);
    QCOMPARE(mainLayout->contentsMargins(), QMargins{});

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

    mTextAutoGenerateTextLineEdit->setText(u"  \n "_s);
    QVERIFY(!mSendMessage->isEnabled());
}

void TextAutoGenerateTextLineEditWidgetTest::shouldStopAnswerInProgress()
{
    // GIVEN
    TextAutoGenerateText::TextAutoGenerateManager manager;
    const QByteArray chatId = manager.createEphemeralChat();
    QVERIFY(!chatId.isEmpty());
    TextAutoGenerateText::TextAutoGenerateTextLineEditWidget w(&manager);
    w.setChatId(chatId);
    auto mSendMessage = w.findChild<TextAutoGenerateText::TextAutoGenerateTextSendButton *>(u"mSendMessage"_s);
    QVERIFY(mSendMessage);
    auto mTextAutoGenerateTextLineEdit = w.findChild<TextAutoGenerateText::TextAutoGenerateTextLineEdit *>(u"mTextAutoGenerateTextLineEdit"_s);
    QVERIFY(mTextAutoGenerateTextLineEdit);

    TextAutoGenerateText::TextAutoGenerateMessage message;
    message.setUuid("answer"_ba);
    message.setSender(TextAutoGenerateText::TextAutoGenerateMessage::Sender::Assistant);
    message.setInProgress(true);
    manager.addMessage(chatId, message);

    // WHEN
    manager.changeInProgress(chatId, message.uuid(), true);

    // THEN
    QCOMPARE(mSendMessage->mode(), TextAutoGenerateText::TextAutoGenerateTextSendButton::Mode::Stop);
    QVERIFY(mSendMessage->isEnabled());
    auto mSpeechToTextButton = w.findChild<QWidget *>(u"mSpeechToTextButton"_s);
    QVERIFY(mSpeechToTextButton);
    QVERIFY(mSpeechToTextButton->isEnabled());

    // WHEN
    QSignalSpy editingFinishedSpy(&w, &TextAutoGenerateText::TextAutoGenerateTextLineEditWidget::editingFinished);
    QTest::keyClicks(mTextAutoGenerateTextLineEdit, u"next"_s);
    QTest::keyClick(mTextAutoGenerateTextLineEdit, Qt::Key_Return);

    // THEN
    QCOMPARE(editingFinishedSpy.count(), 0);
    QCOMPARE(w.text(), u"next"_s);
    QVERIFY(manager.chatInProgress(chatId));

    // WHEN
    mSendMessage->click();

    // THEN
    QVERIFY(!manager.chatInProgress(chatId));
    QCOMPARE(mSendMessage->mode(), TextAutoGenerateText::TextAutoGenerateTextSendButton::Mode::Send);
    QVERIFY(mSendMessage->isEnabled());

    // WHEN
    QTest::keyClick(mTextAutoGenerateTextLineEdit, Qt::Key_Return);

    // THEN
    QCOMPARE(editingFinishedSpy.count(), 1);
    QCOMPARE(editingFinishedSpy.at(0).at(0).toString(), u"next"_s);
    QVERIFY(!mSendMessage->isEnabled());
}

void TextAutoGenerateTextLineEditWidgetTest::shouldNotFocusStopButton()
{
    // GIVEN a model without tools nor attachments: the send button is the only other widget which can have the focus
    TextAutoGenerateText::TextAutoGenerateManager manager;
    const QByteArray chatId = manager.createEphemeralChat();
    TextAutoGenerateText::TextAutoGenerateTextLineEditWidget w(&manager);
    w.setChatId(chatId);
    w.findChild<QWidget *>(u"mTextAutoGenerateToolsWidget"_s)->setEnabled(false);
    w.findChild<QWidget *>(u"mAttachFile"_s)->setEnabled(false);
    auto mTextAutoGenerateTextLineEdit = w.findChild<TextAutoGenerateText::TextAutoGenerateTextLineEdit *>(u"mTextAutoGenerateTextLineEdit"_s);
    auto mSendMessage = w.findChild<QToolButton *>(u"mSendMessage"_s);
    connect(&w, &TextAutoGenerateText::TextAutoGenerateTextLineEditWidget::editingFinished, &manager, [&manager, chatId]() {
        TextAutoGenerateText::TextAutoGenerateMessage message;
        message.setUuid("answer"_ba);
        message.setSender(TextAutoGenerateText::TextAutoGenerateMessage::Sender::Assistant);
        message.setInProgress(true);
        manager.addMessage(chatId, message);
        manager.changeInProgress(chatId, message.uuid(), true);
    });
    w.show();
    w.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&w));
    mTextAutoGenerateTextLineEdit->setFocus();

    // WHEN
    QTest::keyClicks(mTextAutoGenerateTextLineEdit, u"hello"_s);
    QTest::keyClick(mTextAutoGenerateTextLineEdit, Qt::Key_Return);

    // THEN
    QVERIFY(manager.chatInProgress(chatId));
    QVERIFY(mTextAutoGenerateTextLineEdit->hasFocus());

    // WHEN the user switches to another window and comes back
    QWidget otherWindow;
    otherWindow.show();
    otherWindow.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&otherWindow));
    w.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&w));

    // THEN
    QVERIFY(mTextAutoGenerateTextLineEdit->hasFocus());

    // WHEN the answer is stopped with the keyboard
    mSendMessage->setFocus();
    QTest::keyClick(mSendMessage, Qt::Key_Space);

    // THEN
    QVERIFY(!manager.chatInProgress(chatId));
    QVERIFY(mTextAutoGenerateTextLineEdit->hasFocus());
}

void TextAutoGenerateTextLineEditWidgetTest::shouldMoveFocusToEditor()
{
    // GIVEN
    TextAutoGenerateText::TextAutoGenerateManager manager;
    const QByteArray chatId = manager.createEphemeralChat();
    TextAutoGenerateText::TextAutoGenerateMessage message;
    message.setUuid("answer"_ba);
    message.setSender(TextAutoGenerateText::TextAutoGenerateMessage::Sender::Assistant);
    message.setInProgress(true);
    manager.addMessage(chatId, message);
    TextAutoGenerateText::TextAutoGenerateTextLineEditWidget w(&manager);
    w.setChatId(chatId);
    auto mTextAutoGenerateTextLineEdit = w.findChild<TextAutoGenerateText::TextAutoGenerateTextLineEdit *>(u"mTextAutoGenerateTextLineEdit"_s);
    auto mAttachFile = w.findChild<QToolButton *>(u"mAttachFile"_s);
    auto mSendMessage = w.findChild<QToolButton *>(u"mSendMessage"_s);
    w.show();
    w.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&w));
    mAttachFile->setEnabled(true);
    mAttachFile->setFocus();
    QVERIFY(mAttachFile->hasFocus());

    // WHEN the focused button is disabled by an answer
    manager.changeInProgress(chatId, message.uuid(), true);

    // THEN
    QVERIFY(mTextAutoGenerateTextLineEdit->hasFocus());

    // WHEN the answer ends when the stop button has the focus
    mSendMessage->setFocus();
    manager.changeInProgress(chatId, message.uuid(), false);

    // THEN
    QVERIFY(mTextAutoGenerateTextLineEdit->hasFocus());
}

void TextAutoGenerateTextLineEditWidgetTest::shouldIgnoreDoubleClick()
{
    // GIVEN
    TextAutoGenerateText::TextAutoGenerateManager manager;
    const QByteArray chatId = manager.createEphemeralChat();
    TextAutoGenerateText::TextAutoGenerateTextLineEditWidget w(&manager);
    w.setChatId(chatId);
    auto mSendMessage = w.findChild<QToolButton *>(u"mSendMessage"_s);
    int sentMessages = 0;
    connect(&w, &TextAutoGenerateText::TextAutoGenerateTextLineEditWidget::editingFinished, &manager, [&]() {
        TextAutoGenerateText::TextAutoGenerateMessage message;
        message.setUuid("answer"_ba + QByteArray::number(++sentMessages));
        message.setSender(TextAutoGenerateText::TextAutoGenerateMessage::Sender::Assistant);
        message.setInProgress(true);
        manager.addMessage(chatId, message);
        manager.changeInProgress(chatId, message.uuid(), true);
    });
    const auto doubleClick = [mSendMessage]() {
        const QPointF pos = mSendMessage->rect().center();
        for (const auto type : {QEvent::MouseButtonPress, QEvent::MouseButtonRelease, QEvent::MouseButtonDblClick, QEvent::MouseButtonRelease}) {
            const Qt::MouseButtons buttons = type == QEvent::MouseButtonRelease ? Qt::NoButton : Qt::LeftButton;
            QMouseEvent event(type, pos, mSendMessage->mapToGlobal(pos), Qt::LeftButton, buttons, Qt::NoModifier);
            QCoreApplication::sendEvent(mSendMessage, &event);
        }
    };

    // WHEN
    w.setText(u"message"_s);
    doubleClick();

    // THEN
    QCOMPARE(sentMessages, 1);
    QVERIFY(manager.chatInProgress(chatId));

    // WHEN
    w.setText(u"draft"_s);
    doubleClick();

    // THEN
    QCOMPARE(sentMessages, 1);
    QVERIFY(!manager.chatInProgress(chatId));
    QCOMPARE(w.text(), u"draft"_s);
}

void TextAutoGenerateTextLineEditWidgetTest::shouldShowAnswerAlreadyInProgress()
{
    // GIVEN
    TextAutoGenerateText::TextAutoGenerateManager manager;
    const QByteArray chatId = manager.createEphemeralChat();
    manager.setCurrentChatId(chatId);
    TextAutoGenerateText::TextAutoGenerateMessage message;
    message.setUuid("answer"_ba);
    message.setInProgress(true);
    manager.addMessage(chatId, message);
    manager.changeInProgress(chatId, message.uuid(), true);

    // WHEN
    const TextAutoGenerateText::TextAutoGenerateTextLineEditWidget w(&manager);

    // THEN
    auto mSendMessage = w.findChild<TextAutoGenerateText::TextAutoGenerateTextSendButton *>(u"mSendMessage"_s);
    QVERIFY(mSendMessage);
    QCOMPARE(mSendMessage->mode(), TextAutoGenerateText::TextAutoGenerateTextSendButton::Mode::Stop);
}

void TextAutoGenerateTextLineEditWidgetTest::shouldDisableToolsWithoutModelSupport()
{
    // GIVEN
    TextAutoGenerateText::TextAutoGenerateManager manager;
    const TextAutoGenerateText::TextAutoGenerateTextLineEditWidget w(&manager);
    auto mTextAutoGenerateToolsWidget = w.findChild<QWidget *>(u"mTextAutoGenerateToolsWidget"_s);
    QVERIFY(mTextAutoGenerateToolsWidget);

    // WHEN there is no plugin, so no support for tools
    Q_EMIT manager.pluginsInitializedDone();

    // THEN
    QVERIFY(!mTextAutoGenerateToolsWidget->isEnabledTo(mTextAutoGenerateToolsWidget->parentWidget()));
}

void TextAutoGenerateTextLineEditWidgetTest::shouldNotCrashOnDestructionWithSpellChecking()
{
    // GIVEN
    auto w = std::make_unique<TextAutoGenerateText::TextAutoGenerateTextLineEditWidget>(nullptr);
    auto mTextAutoGenerateTextLineEdit = w->findChild<TextAutoGenerateText::TextAutoGenerateTextLineEdit *>(u"mTextAutoGenerateTextLineEdit"_s);
    QVERIFY(mTextAutoGenerateTextLineEdit);
    // The highlighter changes the document when it is destroyed
    mTextAutoGenerateTextLineEdit->createHighlighter();
    w->setText(u"   "_s);

    // WHEN
    w.reset();

    // THEN no slot is called on the destroyed widget
}

#include "moc_textautogeneratetextlineeditwidgettest.cpp"
