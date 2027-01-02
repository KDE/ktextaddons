/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/
#pragma once

#include "textautogeneratetext_private_export.h"
#include <QWidget>
#include <TextAutoGenerateText/TextAutoGenerateToolExchange>
class QListWidget;
class QLabel;
class QPlainTextEdit;
namespace TextAutoGenerateText
{
class TextAutoGenerateJsonPlainTextEditWidget;
class TEXTAUTOGENERATETEXT_TESTS_EXPORT TextAutoGenerateToolExchangeDetailsWidget : public QWidget
{
    Q_OBJECT
public:
    explicit TextAutoGenerateToolExchangeDetailsWidget(QWidget *parent = nullptr);
    ~TextAutoGenerateToolExchangeDetailsWidget() override;

    void setToolExchangeDetails(const QList<TextAutoGenerateToolExchange::ToolExchangeDetails> &detailsList, int currentIndex = 0);

    [[nodiscard]] static QString formatResult(const QString &result);

private:
    TEXTAUTOGENERATETEXT_NO_EXPORT void slotCurrentRowChanged(int row);
    QList<TextAutoGenerateToolExchange::ToolExchangeDetails> mDetailsList;
    QListWidget *const mListWidget;
    QLabel *const mNameLabel;
    QLabel *const mIdLabel;
    TextAutoGenerateJsonPlainTextEditWidget *const mArgumentsEdit;
    QLabel *const mResultLabel;
    QPlainTextEdit *const mResultEdit;
};
}
