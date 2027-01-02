/*
  SPDX-FileCopyrightText: 2025-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "textautogeneratetextlineeditattachmentwidget.h"

#include "textautogeneratetextlineeditattachmentclickablewidget.h"
#include <TextAddonsWidgets/TextAddonsWidgetFlowLayout>
using namespace TextAutoGenerateText;
using namespace Qt::Literals::StringLiterals;
TextAutoGenerateTextLineEditAttachmentWidget::TextAutoGenerateTextLineEditAttachmentWidget(QWidget *parent)
    : QWidget{parent}
    , mMainLayout(new TextAddonsWidgets::TextAddonsWidgetFlowLayout(this))
{
    mMainLayout->setObjectName(u"mainLayout"_s);
    mMainLayout->setContentsMargins({});
    // Otherwise the parent layout adds a spacing for an empty widget
    hide();
}

TextAutoGenerateTextLineEditAttachmentWidget::~TextAutoGenerateTextLineEditAttachmentWidget() = default;

void TextAutoGenerateTextLineEditAttachmentWidget::addAttachments(const QStringList &fileNames)
{
    for (const auto &file : fileNames) {
        addAttachment(file);
    }
}

void TextAutoGenerateTextLineEditAttachmentWidget::addAttachment(const QString &fileName)
{
    if (mMap.contains(fileName)) {
        return;
    }
    auto clickableWidget = new TextAutoGenerateTextLineEditAttachmentClickableWidget(fileName, this);
    connect(clickableWidget,
            &TextAutoGenerateTextLineEditAttachmentClickableWidget::remove,
            this,
            &TextAutoGenerateTextLineEditAttachmentWidget::slotRemoveAttachment);
    mMainLayout->addWidget(clickableWidget);
    mMap.insert(fileName, clickableWidget);
    show();
}

void TextAutoGenerateTextLineEditAttachmentWidget::slotRemoveAttachment(const QString &fileName)
{
    TextAutoGenerateTextLineEditAttachmentClickableWidget *userWidget = mMap.value(fileName);
    if (userWidget) {
        if (const int index = mMainLayout->indexOf(userWidget); index != -1) {
            userWidget->deleteLater();
            delete mMainLayout->takeAt(index);
            mMap.remove(fileName);
            setVisible(!mMap.isEmpty());
        }
    }
}

QList<TextAutoGenerateText::TextAutoGenerateAttachmentUtils::AttachmentElementInfo>
TextAutoGenerateTextLineEditAttachmentWidget::attachmentElementInfoList() const
{
    QList<TextAutoGenerateText::TextAutoGenerateAttachmentUtils::AttachmentElementInfo> lst;
    lst.reserve(mMap.count());
    for (const auto &v : std::as_const(mMap)) {
        lst.append(TextAutoGenerateAttachmentUtils::createAttachmentElementInfoFromFile(v->fileName()));
    }
    return lst;
}

void TextAutoGenerateTextLineEditAttachmentWidget::clear()
{
    mMainLayout->clearAndDeleteWidgets();
    mMap.clear();
    hide();
}

#include "moc_textautogeneratetextlineeditattachmentwidget.cpp"
