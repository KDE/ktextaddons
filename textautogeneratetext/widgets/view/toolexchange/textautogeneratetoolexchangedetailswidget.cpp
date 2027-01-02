/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/
#include "textautogeneratetoolexchangedetailswidget.h"
#include "debug/textautogeneratejsonplaintexteditwidget.h"

#include <KLocalizedString>
#include <QFontDatabase>
#include <QFormLayout>
#include <QJsonDocument>
#include <QLabel>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QSplitter>
#include <QVBoxLayout>

using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateText;

namespace
{
[[nodiscard]] QPlainTextEdit *createTextEdit(QWidget *parent)
{
    auto edit = new QPlainTextEdit(parent);
    edit->setReadOnly(true);
    edit->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    return edit;
}
}

TextAutoGenerateToolExchangeDetailsWidget::TextAutoGenerateToolExchangeDetailsWidget(QWidget *parent)
    : QWidget{parent}
    , mListWidget(new QListWidget(this))
    , mNameLabel(new QLabel(this))
    , mIdLabel(new QLabel(this))
    , mArgumentsEdit(new TextAutoGenerateJsonPlainTextEditWidget(this))
    , mResultLabel(new QLabel(this))
    , mResultEdit(createTextEdit(this))
{
    auto mainLayout = new QVBoxLayout(this);
    mainLayout->setObjectName(u"mainLayout"_s);
    mainLayout->setContentsMargins({});

    auto splitter = new QSplitter(this);
    splitter->setObjectName(u"splitter"_s);
    splitter->setChildrenCollapsible(false);
    mainLayout->addWidget(splitter);

    mListWidget->setObjectName(u"mListWidget"_s);
    splitter->addWidget(mListWidget);

    auto detailsSplitter = new QSplitter(Qt::Vertical, this);
    detailsSplitter->setObjectName(u"detailsSplitter"_s);
    splitter->addWidget(detailsSplitter);

    auto detailsWidget = new QWidget(splitter);
    detailsWidget->setObjectName(u"detailsWidget"_s);
    auto detailsLayout = new QVBoxLayout(detailsWidget);
    detailsLayout->setObjectName(u"detailsLayout"_s);
    detailsLayout->setContentsMargins({});

    auto formLayout = new QFormLayout;
    formLayout->setObjectName(u"formLayout"_s);
    mNameLabel->setObjectName(u"mNameLabel"_s);
    mNameLabel->setTextFormat(Qt::PlainText);
    mNameLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    formLayout->addRow(i18nc("@label", "Tool:"), mNameLabel);
    mIdLabel->setObjectName(u"mIdLabel"_s);
    mIdLabel->setTextFormat(Qt::PlainText);
    mIdLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    formLayout->addRow(i18nc("@label", "Id:"), mIdLabel);
    detailsLayout->addLayout(formLayout);

    auto argumentsWidget = new QWidget(this);
    argumentsWidget->setObjectName(u"argumentsWidget"_s);

    auto argumentsWidgetLayout = new QVBoxLayout(argumentsWidget);
    argumentsWidgetLayout->setObjectName(u"argumentsWidgetLayout"_s);
    argumentsWidgetLayout->setContentsMargins({});

    auto argumentsLabel = new QLabel(i18nc("@label", "Arguments:"), argumentsWidget);
    argumentsLabel->setObjectName(u"argumentsLabel"_s);
    argumentsWidgetLayout->addWidget(argumentsLabel);
    mArgumentsEdit->setObjectName(u"mArgumentsEdit"_s);
    argumentsWidgetLayout->addWidget(mArgumentsEdit, 1);
    detailsLayout->addWidget(argumentsWidget);

    // Result
    auto resultWidget = new QWidget(this);
    resultWidget->setObjectName(u"resultWidget"_s);
    auto resultWidgetLayout = new QVBoxLayout(resultWidget);
    resultWidgetLayout->setObjectName(u"resultWidgetLayout"_s);
    resultWidgetLayout->setContentsMargins({});

    mResultLabel->setObjectName(u"mResultLabel"_s);
    resultWidgetLayout->addWidget(mResultLabel);
    mResultEdit->setObjectName(u"mResultEdit"_s);
    resultWidgetLayout->addWidget(mResultEdit);

    detailsSplitter->addWidget(detailsWidget);
    detailsSplitter->addWidget(resultWidget);

    connect(mListWidget, &QListWidget::currentRowChanged, this, &TextAutoGenerateToolExchangeDetailsWidget::slotCurrentRowChanged);
    slotCurrentRowChanged(-1);
}

TextAutoGenerateToolExchangeDetailsWidget::~TextAutoGenerateToolExchangeDetailsWidget() = default;

void TextAutoGenerateToolExchangeDetailsWidget::setToolExchangeDetails(const QList<TextAutoGenerateToolExchange::ToolExchangeDetails> &detailsList,
                                                                       int currentIndex)
{
    mDetailsList = detailsList;
    mListWidget->clear();
    for (int i = 0; i < mDetailsList.count(); ++i) {
        const auto &details = mDetailsList.at(i);
        auto item = new QListWidgetItem(u"%1. %2"_s.arg(i + 1).arg(details.name), mListWidget);
        item->setIcon(QIcon::fromTheme(details.hasResult ? u"dialog-ok"_s : u"view-refresh"_s));
    }
    if (!mDetailsList.isEmpty()) {
        mListWidget->setCurrentRow(qBound(0, currentIndex, static_cast<int>(mDetailsList.count()) - 1));
    }
}

QString TextAutoGenerateToolExchangeDetailsWidget::formatResult(const QString &result)
{
    QJsonParseError error;
    const QJsonDocument doc = QJsonDocument::fromJson(result.toUtf8(), &error);
    if (error.error != QJsonParseError::NoError || doc.isNull()) {
        return result;
    }
    return QString::fromUtf8(doc.toJson(QJsonDocument::Indented)).trimmed();
}

void TextAutoGenerateToolExchangeDetailsWidget::slotCurrentRowChanged(int row)
{
    if (row < 0 || row >= mDetailsList.count()) {
        mNameLabel->clear();
        mIdLabel->clear();
        mArgumentsEdit->setPlainText({});
        mResultLabel->setText(i18nc("@label", "Result:"));
        mResultEdit->clear();
        return;
    }
    const auto &details = mDetailsList.at(row);
    mNameLabel->setText(details.name);
    mIdLabel->setText(details.id);
    mArgumentsEdit->setPlainText(details.arguments);
    if (details.hasResult) {
        mResultLabel->setText(i18ncp("@label", "Result (%1 character):", "Result (%1 characters):", details.result.size()));
        mResultEdit->setPlainText(formatResult(details.result));
    } else {
        mResultLabel->setText(i18nc("@label", "Result:"));
        mResultEdit->setPlainText(i18n("No result yet."));
    }
}

#include "moc_textautogeneratetoolexchangedetailswidget.cpp"
