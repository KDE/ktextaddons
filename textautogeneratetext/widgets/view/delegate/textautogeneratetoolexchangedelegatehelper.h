/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/
#pragma once

#include <QIcon>
#include <QObject>
#include <QStyleOptionViewItem>
class QPainter;
class QMouseEvent;
namespace TextAutoGenerateText
{
class TextAutoGenerateMessage;
/*
 * Draws the tool exchange block (tool calls and their results) of a message:
 * a header line which can be clicked to expand/collapse the list of tools,
 * and an icon to show full details of tools.
 */
class TextAutoGenerateToolExchangeDelegateHelper : public QObject
{
    Q_OBJECT
public:
    explicit TextAutoGenerateToolExchangeDelegateHelper(QObject *parent = nullptr);
    ~TextAutoGenerateToolExchangeDelegateHelper() override;

    void draw(const TextAutoGenerateText::TextAutoGenerateMessage &message,
              QPainter *painter,
              QRect toolExchangeRect,
              const QModelIndex &index,
              const QStyleOptionViewItem &option) const;
    [[nodiscard]] QSize sizeHint(const TextAutoGenerateText::TextAutoGenerateMessage &message, int maxWidth, const QStyleOptionViewItem &option) const;

    [[nodiscard]] bool handleMouseEvent(const TextAutoGenerateText::TextAutoGenerateMessage &message,
                                        QMouseEvent *mouseEvent,
                                        QRect toolExchangeRect,
                                        const QStyleOptionViewItem &option,
                                        const QModelIndex &index);

    /*
     * Returns true if clicking at \a pos does something.
     */
    [[nodiscard]] bool
    isClickable(const TextAutoGenerateText::TextAutoGenerateMessage &message, QPoint pos, QRect toolExchangeRect, const QStyleOptionViewItem &option) const;

Q_SIGNALS:
    /*
     * Emitted to show full details of tools of message \a index, starting with tool \a toolIndex.
     */
    void showToolExchangeDetails(const QModelIndex &index, int toolIndex);

private:
    struct ToolExchangeLayout {
        QString headerText;
        QRect headerRect;
        QRect expandIconRect;
        QRect headerTextRect;
        QRect detailsIconRect;
        QStringList toolLines;
        QList<QRect> toolLineRects;

        [[nodiscard]] bool isClickable(QPoint pos) const;
    };
    [[nodiscard]] TextAutoGenerateToolExchangeDelegateHelper::ToolExchangeLayout
    layoutToolExchange(const TextAutoGenerateText::TextAutoGenerateMessage &message, const QStyleOptionViewItem &option, QRect toolExchangeRect) const;
    const QIcon mExpandedIcon;
    const QIcon mCollapsedIcon;
    const QIcon mCollapsedRtlIcon;
    const QIcon mDetailsIcon;
};
}
