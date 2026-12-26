/*
  SPDX-FileCopyrightText: 2025-2026 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "textautogeneratelistviewtest.h"
#include "core/models/textautogeneratemessagesmodel.h"
#include "core/textautogeneratemanager.h"
#include "widgets/view/textautogeneratelistview.h"
#include <QMouseEvent>
#include <QStandardPaths>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
QTEST_MAIN(TextAutoGenerateListViewTest);

TextAutoGenerateListViewTest::TextAutoGenerateListViewTest(QObject *parent)
    : QObject{parent}
{
    QStandardPaths::setTestModeEnabled(true);
}

void TextAutoGenerateListViewTest::shouldHaveDefaultValues()
{
    TextAutoGenerateText::TextAutoGenerateListView w(nullptr);
    QCOMPARE(w.verticalScrollMode(), QAbstractItemView::ScrollPerPixel);
}

void TextAutoGenerateListViewTest::shouldKeepCursorWhenClickingOnIcon()
{
    // GIVEN
    TextAutoGenerateText::TextAutoGenerateManager manager;
    const QByteArray chatId = manager.createNewChat(u"chat"_s, TextAutoGenerateText::TextAutoGenerateChat::Persistence::Ephemeral);
    TextAutoGenerateText::TextAutoGenerateListView w(&manager);
    w.setChatId(chatId);
    w.resize(600, 400);
    w.show();
    TextAutoGenerateText::TextAutoGenerateMessage message;
    message.setUuid("uuid"_ba);
    message.setSender(TextAutoGenerateText::TextAutoGenerateMessage::Sender::Assistant);
    message.setInProgress(false);
    message.setContent(u"Some text"_s);
    message.generateHtml();
    manager.messagesModelFromChatId(chatId)->addMessage(message);
    QVERIFY(QTest::qWaitForWindowExposed(&w));

    QWidget *viewport = w.viewport();
    const auto sendMouseEvent = [viewport](QEvent::Type type, QPoint pos, Qt::MouseButton button, Qt::MouseButtons buttons) {
        QMouseEvent event(type, QPointF(pos), QPointF(viewport->mapToGlobal(pos)), button, buttons, Qt::NoModifier);
        QCoreApplication::sendEvent(viewport, &event);
    };
    // The copy icon is the rightmost one
    const auto moveToCopyIcon = [&]() {
        for (int x = viewport->width() - 1; x >= 0; x -= 4) {
            for (int y = 0; y < viewport->height(); y += 4) {
                sendMouseEvent(QEvent::MouseMove, {x, y}, Qt::NoButton, Qt::NoButton);
                if (viewport->cursor().shape() == Qt::PointingHandCursor) {
                    return QPoint(x, y);
                }
            }
        }
        return QPoint(-1, -1);
    };
    const QPoint iconPos = moveToCopyIcon();
    QVERIFY(iconPos.x() >= 0);

    // WHEN
    sendMouseEvent(QEvent::MouseButtonPress, iconPos, Qt::LeftButton, Qt::LeftButton);
    // THEN
    QCOMPARE(viewport->cursor().shape(), Qt::PointingHandCursor);

    // WHEN
    sendMouseEvent(QEvent::MouseButtonRelease, iconPos, Qt::LeftButton, Qt::NoButton);
    // THEN
    QCOMPARE(viewport->cursor().shape(), Qt::PointingHandCursor);

    // WHEN
    sendMouseEvent(QEvent::MouseMove, {1, 1}, Qt::NoButton, Qt::NoButton);
    // THEN
    QCOMPARE(viewport->cursor().shape(), Qt::ArrowCursor);
}

#include "moc_textautogeneratelistviewtest.cpp"
