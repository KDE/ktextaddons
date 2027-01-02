/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "textautogeneratelistviewdelegatetest.h"
#include "core/models/textautogeneratemessagesmodel.h"
#include "core/textautogenerateattachments.h"
#include "widgets/view/delegate/textautogeneratelistviewdelegate.h"
#include <KColorScheme>
#include <QAbstractTextDocumentLayout>
#include <QJsonObject>
#include <QListView>
#include <QMouseEvent>
#include <QPainter>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTest>
#include <TextUtils/TextUtilsColorsAndMessageViewStyle>

QTEST_MAIN(TextAutoGenerateListViewDelegateTest);

using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateText;

namespace
{
TextAutoGenerateMessage createMessage(TextAutoGenerateMessage::Sender sender, const QString &content)
{
    TextAutoGenerateMessage message;
    message.setUuid("uuid"_ba);
    message.setSender(sender);
    message.setInProgress(false);
    message.setContent(content);
    message.generateHtml();
    return message;
}

QString longText()
{
    return u"Lorem ipsum dolor sit amet consectetur. "_s.repeated(50);
}

struct TestView {
    explicit TestView(const TextAutoGenerateMessage &message)
        : delegate(nullptr, &view)
    {
        model.addMessage(message);
        view.setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
        view.setItemDelegate(&delegate);
        view.setModel(&model);
    }

    [[nodiscard]] QModelIndex index() const
    {
        return model.index(0, 0);
    }

    [[nodiscard]] QStyleOptionViewItem option(int width = 600) const
    {
        QStyleOptionViewItem option;
        option.initFrom(&view);
        option.widget = &view;
        option.rect = QRect(0, 0, width, 100);
        return option;
    }

    // Shapes on a grid which covers the whole message
    [[nodiscard]] QList<Qt::CursorShape> shapes(int width = 600) const
    {
        QList<Qt::CursorShape> list;
        for (int y = 0; y < 900; y += 10) {
            for (int x = 0; x < width; x += 10) {
                list.append(delegate.cursorShapeAt({x, y}, option(width), index()));
            }
        }
        return list;
    }

    TextAutoGenerateMessagesModel model;
    QListView view;
    TextAutoGenerateListViewDelegate delegate;
};
}

TextAutoGenerateListViewDelegateTest::TextAutoGenerateListViewDelegateTest(QObject *parent)
    : QObject{parent}
{
    QStandardPaths::setTestModeEnabled(true);
}

void TextAutoGenerateListViewDelegateTest::shouldShowHandWhereClickDoesSomething_data()
{
    QTest::addColumn<TextAutoGenerateMessage::Sender>("sender");
    QTest::addColumn<bool>("hasTools");
    QTest::addColumn<bool>("expanded");
    QTest::newRow("user") << TextAutoGenerateMessage::Sender::User << false << false;
    QTest::newRow("assistant") << TextAutoGenerateMessage::Sender::Assistant << false << false;
    QTest::newRow("tools-collapsed") << TextAutoGenerateMessage::Sender::Assistant << true << false;
    QTest::newRow("tools-expanded") << TextAutoGenerateMessage::Sender::Assistant << true << true;
}

void TextAutoGenerateListViewDelegateTest::shouldShowHandWhereClickDoesSomething()
{
    QFETCH(TextAutoGenerateMessage::Sender, sender);
    QFETCH(bool, hasTools);
    QFETCH(bool, expanded);

    // GIVEN
    TextAutoGenerateMessage message = createMessage(sender, u"Some text"_s);
    if (hasTools) {
        TextAutoGenerateReply::ToolCallArgumentInfo toolCall;
        toolCall.id = "call_1";
        toolCall.toolName = "weather";
        toolCall.arguments = QJsonObject{{"city"_L1, u"Paris"_s}};
        message.appendToolExchange({}, {toolCall}, {{"call_1"_ba, u"Sunny"_s}});
        message.setToolExchangeExpanded(expanded);
    }
    TestView test(message);
    const QStyleOptionViewItem option = test.option();

    int clickable = 0;
    for (int y = 0; y < 200; y += 6) {
        for (int x = 0; x < option.rect.width(); x += 6) {
            const QPoint pos(x, y);
            // WHEN
            const Qt::CursorShape shape = test.delegate.cursorShapeAt(pos, option, test.index());
            QMouseEvent event(QEvent::MouseButtonRelease, QPointF(pos), QPointF(pos), Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
            const bool handled = test.delegate.mouseEvent(&event, option, test.index());
            test.model.setData(test.index(), expanded, TextAutoGenerateMessagesModel::ToolExchangeExpandedRole);

            // THEN
            QVERIFY2(handled == (shape == Qt::PointingHandCursor), qPrintable(u"pos %1,%2"_s.arg(x).arg(y)));
            clickable += handled;
        }
    }
    QVERIFY(clickable > 0);
}

void TextAutoGenerateListViewDelegateTest::shouldShowHandOnLink()
{
    // GIVEN
    TestView test(createMessage(TextAutoGenerateMessage::Sender::Assistant, u"[A link](https://www.kde.org) and some text"_s));
    test.view.resize(600, 400);
    test.view.show();
    QStyleOptionViewItem option = test.option();
    option.rect = test.view.visualRect(test.index());

    int linkPoints = 0;
    for (int y = 0; y < option.rect.height(); y += 3) {
        for (int x = 0; x < option.rect.width() / 2; x += 3) {
            const bool isLink = !test.delegate.urlAt(test.index(), {x, y}).isEmpty();
            // WHEN
            const Qt::CursorShape shape = test.delegate.cursorShapeAt({x, y}, option, test.index());
            // THEN
            QCOMPARE(shape, isLink ? Qt::PointingHandCursor : Qt::ArrowCursor);
            linkPoints += isLink;
        }
    }
    QVERIFY(linkPoints > 0);
}

void TextAutoGenerateListViewDelegateTest::shouldShowWhatsThisOnInfoIcon()
{
    // GIVEN
    const TestView answer(createMessage(TextAutoGenerateMessage::Sender::Assistant, u"Some text"_s));
    const TestView question(createMessage(TextAutoGenerateMessage::Sender::User, u"Some text"_s));

    // WHEN
    const auto answerShapes = answer.shapes();
    const auto questionShapes = question.shapes();

    // Then only the answer has an info icon
    QVERIFY(answerShapes.contains(Qt::WhatsThisCursor));
    QVERIFY(!questionShapes.contains(Qt::WhatsThisCursor));
}

void TextAutoGenerateListViewDelegateTest::shouldShowHandOnFileWithIdentifier()
{
    // GIVEN
    const auto handCount = [](const QByteArray &attachmentId) {
        TextAutoGenerateAttachment attachment;
        attachment.setName(u"file.txt"_s);
        attachment.setMimeType("text/plain"_ba);
        attachment.setAttachmentType(TextAutoGenerateAttachment::AttachmentType::File);
        attachment.setAttachmentId(attachmentId);
        TextAutoGenerateAttachments attachments;
        attachments.setMessageAttachments({attachment});
        TextAutoGenerateMessage message = createMessage(TextAutoGenerateMessage::Sender::User, u"Some text"_s);
        message.setMessageAttachments(attachments);
        return TestView(message).shapes().count(Qt::PointingHandCursor);
    };

    // WHEN
    const auto withIdentifier = handCount("id"_ba);
    const auto withoutIdentifier = handCount({});

    // THEN
    QVERIFY(withIdentifier > withoutIdentifier);
}

void TextAutoGenerateListViewDelegateTest::shouldNotRelayoutTextWhenHovering_data()
{
    QTest::addColumn<TextAutoGenerateMessage::Sender>("sender");
    QTest::newRow("user") << TextAutoGenerateMessage::Sender::User;
    QTest::newRow("assistant") << TextAutoGenerateMessage::Sender::Assistant;
}

void TextAutoGenerateListViewDelegateTest::shouldNotRelayoutTextWhenHovering()
{
    QFETCH(TextAutoGenerateMessage::Sender, sender);
    // GIVEN
    // Short lines: the text is drawn narrower than the width used to measure it
    TestView test(createMessage(sender, u"Lorem ipsum dolor sit amet\n\n"_s.repeated(50)));
    const QPoint textPos(540, 60);
    (void)test.delegate.cursorShapeAt(textPos, test.option(), test.index());
    const QTextDocument *doc = test.delegate.documentForIndex(test.index(), -1);
    const qreal textWidth = doc->textWidth();
    QSignalSpy spy(doc->documentLayout(), &QAbstractTextDocumentLayout::documentSizeChanged);

    // WHEN
    for (int i = 0; i < 5; ++i) {
        (void)test.delegate.cursorShapeAt(textPos + QPoint(i, 0), test.option(), test.index());
    }

    // THEN
    QCOMPARE(test.delegate.documentForIndex(test.index(), -1), doc);
    QCOMPARE(doc->textWidth(), textWidth);
    QCOMPARE(spy.count(), 0);
}

void TextAutoGenerateListViewDelegateTest::shouldMeasureTextAgain()
{
    // GIVEN
    TestView test(createMessage(TextAutoGenerateMessage::Sender::Assistant, longText()));
    const auto wideShapes = test.shapes(600);

    // When the width changes
    const auto narrowShapes = test.shapes(400);
    // THEN
    QCOMPARE(narrowShapes, TestView(createMessage(TextAutoGenerateMessage::Sender::Assistant, longText())).shapes(400));

    // When the text changes
    (void)test.model.editMessage("uuid"_ba, u"Short"_s);
    test.delegate.clearDocumentCache();
    // THEN
    const auto shortShapes = test.shapes(400);
    QCOMPARE(shortShapes, TestView(createMessage(TextAutoGenerateMessage::Sender::Assistant, u"Short"_s)).shapes(400));
    QVERIFY(shortShapes != narrowShapes);
}

void TextAutoGenerateListViewDelegateTest::shouldShowMessageState()
{
    // GIVEN
    TestView test(createMessage(TextAutoGenerateMessage::Sender::User, longText()));
    const auto render = [&test](bool editing, bool textToSpeech) {
        (void)test.model.setData(test.index(), editing, TextAutoGenerateMessagesModel::EditingRole);
        (void)test.model.setData(test.index(), textToSpeech, TextAutoGenerateMessagesModel::TextToSpeechInProgressRole);
        QStyleOptionViewItem option = test.option();
        // The outline must stay visible in an inactive window
        option.palette.setColor(QPalette::Inactive, QPalette::Highlight, Qt::white);
        option.palette.setCurrentColorGroup(QPalette::Inactive);
        QImage image(option.rect.size(), QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::white);
        QPainter painter(&image);
        test.delegate.paint(&painter, option, test.index());
        return image;
    };

    // WHEN
    const QImage normal = render(false, false);
    const QImage editing = render(true, false);
    const QImage textToSpeech = render(false, true);
    const QImage both = render(true, true);

    // THEN
    QCOMPARE(render(false, false), normal);
    QVERIFY(editing != normal);
    QVERIFY(textToSpeech != normal);
    QVERIFY(textToSpeech != editing);
    // Both outlines are visible on the top edge
    const auto hasColor = [](const QImage &image, const QColor &color) {
        for (int y = 0; y < 20; ++y) {
            if (image.pixelColor(image.width() / 2, y) == color) {
                return true;
            }
        }
        return false;
    };
    const QColor editingColor = test.option().palette.color(QPalette::Active, QPalette::Highlight);
    const QColor textToSpeechColor = TextUtils::TextUtilsColorsAndMessageViewStyle::self().schemeView().foreground(KColorScheme::PositiveText).color();
    QVERIFY(hasColor(editing, editingColor));
    QVERIFY(hasColor(textToSpeech, textToSpeechColor));
    QVERIFY(hasColor(both, editingColor));
    QVERIFY(hasColor(both, textToSpeechColor));
}

#include "moc_textautogeneratelistviewdelegatetest.cpp"
