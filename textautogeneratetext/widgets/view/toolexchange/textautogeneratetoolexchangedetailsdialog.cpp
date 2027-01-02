/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/
#include "textautogeneratetoolexchangedetailsdialog.h"
#include "textautogeneratetoolexchangedetailswidget.h"

#include <KLocalizedString>
#include <QDialogButtonBox>
#include <QVBoxLayout>
#include <TextAddonsWidgets/LoadDialogSizeUtils>

using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateText;
namespace
{
constexpr auto myTextAutoGenerateToolExchangeDetailsDialogGroupName = "TextAutoGenerateToolExchangeDetailsDialog"_L1;
}

TextAutoGenerateToolExchangeDetailsDialog::TextAutoGenerateToolExchangeDetailsDialog(QWidget *parent)
    : QDialog(parent)
    , mToolExchangeDetailsWidget(new TextAutoGenerateToolExchangeDetailsWidget(this))
{
    setWindowTitle(i18nc("@title:window", "Tools Used"));

    auto mainLayout = new QVBoxLayout(this);
    mainLayout->setObjectName(u"mainLayout"_s);

    mToolExchangeDetailsWidget->setObjectName(u"mToolExchangeDetailsWidget"_s);
    mainLayout->addWidget(mToolExchangeDetailsWidget);

    auto button = new QDialogButtonBox(QDialogButtonBox::Close, this);
    button->setObjectName(u"button"_s);
    mainLayout->addWidget(button);
    connect(button, &QDialogButtonBox::rejected, this, &TextAutoGenerateToolExchangeDetailsDialog::reject);
    TextAddonsWidgets::LoadDialogSizeUtils::manageDialogSize(this, myTextAutoGenerateToolExchangeDetailsDialogGroupName, QSize(700, 500));
}

TextAutoGenerateToolExchangeDetailsDialog::~TextAutoGenerateToolExchangeDetailsDialog() = default;

void TextAutoGenerateToolExchangeDetailsDialog::setToolExchangeDetails(const QList<TextAutoGenerateToolExchange::ToolExchangeDetails> &detailsList,
                                                                       int currentIndex)
{
    mToolExchangeDetailsWidget->setToolExchangeDetails(detailsList, currentIndex);
}

#include "moc_textautogeneratetoolexchangedetailsdialog.cpp"
