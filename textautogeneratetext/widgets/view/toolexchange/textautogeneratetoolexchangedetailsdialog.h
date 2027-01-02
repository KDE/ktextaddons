/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/
#pragma once

#include "textautogeneratetext_private_export.h"
#include <QDialog>
#include <TextAutoGenerateText/TextAutoGenerateToolExchange>
namespace TextAutoGenerateText
{
class TextAutoGenerateToolExchangeDetailsWidget;
class TEXTAUTOGENERATETEXT_TESTS_EXPORT TextAutoGenerateToolExchangeDetailsDialog : public QDialog
{
    Q_OBJECT
public:
    explicit TextAutoGenerateToolExchangeDetailsDialog(QWidget *parent = nullptr);
    ~TextAutoGenerateToolExchangeDetailsDialog() override;

    void setToolExchangeDetails(const QList<TextAutoGenerateToolExchange::ToolExchangeDetails> &detailsList, int currentIndex = 0);

private:
    TextAutoGenerateToolExchangeDetailsWidget *const mToolExchangeDetailsWidget;
};
}
