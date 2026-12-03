/*
  SPDX-FileCopyrightText: 2025-2026 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "textautogeneratetextinstancesmanagerlistviewdelegate.h"
#include "core/models/textautogeneratetextinstancemodel.h"
#include <QApplication>
#include <QPainter>

using namespace TextAutoGenerateText;
TextAutoGenerateTextInstancesManagerListViewDelegate::TextAutoGenerateTextInstancesManagerListViewDelegate(QObject *parent)
    : QStyledItemDelegate{parent}
{
}

TextAutoGenerateTextInstancesManagerListViewDelegate::~TextAutoGenerateTextInstancesManagerListViewDelegate() = default;

void TextAutoGenerateTextInstancesManagerListViewDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    if (!index.isValid()) {
        return;
    }

    // Get the text and split it into two lines
    const QString text = index.data(Qt::DisplayRole).toString();
    if (text.isEmpty()) {
        QStyledItemDelegate::paint(painter, option, index);
        return;
    }

    const QString translatedPluginName = index.data(TextAutoGenerateTextInstanceModel::TranslatedPluginName).toString();
    if (translatedPluginName.isEmpty()) {
        QStyledItemDelegate::paint(painter, option, index);
        return;
    }

    QStyleOptionViewItem opt(option);
    initStyleOption(&opt, index);
    opt.showDecorationSelected = true;
    const QWidget *widget = opt.widget;
    QStyle *style = widget ? widget->style() : QApplication::style();
    style->drawPrimitive(QStyle::PE_PanelItemViewItem, &opt, painter, widget);

    painter->save();

    // Use the same geometry as the default delegate for checkbox and text
    if (opt.features & QStyleOptionViewItem::HasCheckIndicator) {
        QStyleOptionViewItem checkOpt(opt);
        checkOpt.rect = style->subElementRect(QStyle::SE_ItemViewItemCheckIndicator, &opt, widget);
        checkOpt.state &= ~QStyle::State_HasFocus;
        switch (opt.checkState) {
        case Qt::Unchecked:
            checkOpt.state |= QStyle::State_Off;
            break;
        case Qt::PartiallyChecked:
            checkOpt.state |= QStyle::State_NoChange;
            break;
        case Qt::Checked:
            checkOpt.state |= QStyle::State_On;
            break;
        }
        style->drawPrimitive(QStyle::PE_IndicatorItemViewItemCheck, &checkOpt, painter, widget);
    }

    const int textMargin = style->pixelMetric(QStyle::PM_FocusFrameHMargin, nullptr, widget) + 1;
    const QRect textRect = style->subElementRect(QStyle::SE_ItemViewItemText, &opt, widget).adjusted(textMargin, 0, -textMargin, 0);

    const bool isDefault = index.data(TextAutoGenerateTextInstanceModel::IsDefault).toBool();
    QFont f = option.font;
    if (isDefault) {
        f.setBold(true);
    }
    // Set the painter font
    painter->setFont(f);

    // Calculate the text rectangles
    const QFontMetrics fontMetrics(f);
    const QRect rect = option.rect;

    // Draw the two lines
    painter->setPen((option.state & QStyle::State_Selected) ? option.palette.highlightedText().color() : option.palette.text().color());
    const QRect line1Rect(textRect.left(), rect.top(), textRect.width(), fontMetrics.height());
    painter->drawText(line1Rect, Qt::AlignLeft | Qt::AlignVCenter, text);
    f.setItalic(true);
    f.setPointSize(f.pointSize() - 2);
    painter->setFont(f);
    const QRect line2Rect(textRect.left(), rect.top() + fontMetrics.height(), textRect.width(), fontMetrics.height());
    painter->drawText(line2Rect, Qt::AlignLeft | Qt::AlignVCenter, translatedPluginName);
    painter->restore();
}

QSize TextAutoGenerateTextInstancesManagerListViewDelegate::sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    const QFontMetrics fontMetrics(option.font);
    const int height = fontMetrics.height() * 2; // Height for two lines

    const QString pluginName = index.data(TextAutoGenerateTextInstanceModel::PluginName).toString();
    int widthDescription = 0;
    if (!pluginName.isEmpty()) {
        QFont f = option.font;
        f.setItalic(true);
        f.setPointSize(f.pointSize() - 2);
        widthDescription = fontMetrics.horizontalAdvance(pluginName);
    }

    const int width = qMax(fontMetrics.horizontalAdvance(index.data(Qt::DisplayRole).toString()), widthDescription);
    return QSize(width, height);
}

#include "moc_textautogeneratetextinstancesmanagerlistviewdelegate.cpp"
