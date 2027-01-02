/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "textautogeneratetextsendbutton.h"
#include <KLocalizedString>
#include <QPainter>

using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateText;
TextAutoGenerateTextSendButton::TextAutoGenerateTextSendButton(QWidget *parent)
    : QToolButton(parent)
{
    setAutoRaise(true);
    updateMode();
}

TextAutoGenerateTextSendButton::~TextAutoGenerateTextSendButton() = default;

TextAutoGenerateTextSendButton::Mode TextAutoGenerateTextSendButton::mode() const
{
    return mMode;
}

void TextAutoGenerateTextSendButton::setMode(Mode mode)
{
    if (mMode != mode) {
        mMode = mode;
        updateMode();
    }
}

void TextAutoGenerateTextSendButton::updateMode()
{
    switch (mMode) {
    case Mode::Send:
        setIcon(QIcon::fromTheme(u"document-send"_s));
        setToolTip(i18nc("@info:tooltip", "Send"));
        break;
    case Mode::Stop:
        setIcon(QIcon::fromTheme(u"media-playback-stop"_s));
        setToolTip(i18nc("@info:tooltip", "Stop"));
        break;
    }
}

QSize TextAutoGenerateTextSendButton::sizeHint() const
{
    const QSize size = QToolButton::sizeHint();
    const int side = qMax(size.width(), size.height());
    return {side, side};
}

void TextAutoGenerateTextSendButton::paintEvent([[maybe_unused]] QPaintEvent *event)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    QColor color = palette().color(isEnabled() ? QPalette::Highlight : QPalette::Mid);
    if (isDown()) {
        color = color.darker(120);
    } else if (isEnabled() && underMouse()) {
        color = color.lighter(115);
    }
    const int side = qMin(width(), height());
    QRectF circle(0, 0, side, side);
    circle.moveCenter(QRectF(rect()).center());
    painter.setPen(hasFocus() ? QPen(palette().color(QPalette::Text), 1) : QPen(Qt::NoPen));
    painter.setBrush(color);
    painter.drawEllipse(circle.adjusted(1, 1, -1, -1));

    QRect iconRect(QPoint(0, 0), iconSize());
    iconRect.moveCenter(rect().center());
    icon().paint(&painter, iconRect, Qt::AlignCenter, isEnabled() ? QIcon::Selected : QIcon::Disabled);
}

void TextAutoGenerateTextSendButton::mouseDoubleClickEvent([[maybe_unused]] QMouseEvent *event)
{
    // The first click changed the action of the button
}

#include "moc_textautogeneratetextsendbutton.cpp"
