/*
  SPDX-FileCopyrightText: 2023-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once
#include "bergamotengineutils.h"
#include "libbergamot_export.h"
#include <QWidget>
class BergamotEngineSettingsWidget;
class QTabWidget;
class BergamotEngineLanguageWidget;
/*!
 * \class BergamotEngineWidget
 * \inmodule TextTranslator
 * \inheaderfile bergamotenginewidget.h
 */
class LIBBERGAMOT_EXPORT BergamotEngineWidget : public QWidget
{
    Q_OBJECT
public:
    /*!
     */
    explicit BergamotEngineWidget(QWidget *parent = nullptr);
    /*!
     */
    ~BergamotEngineWidget() override;

    /*!
     */
    void setSettingsInfo(const BergamotEngineUtils::SettingsInfo &info);
    /*!
     */
    [[nodiscard]] BergamotEngineUtils::SettingsInfo settingsInfo() const;

private:
    QTabWidget *const mTabWidget;
    BergamotEngineLanguageWidget *const mLanguageWidget;
    BergamotEngineSettingsWidget *const mSettingsWidget;
};
