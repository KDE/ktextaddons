/*
  SPDX-FileCopyrightText: 2023-2026 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include "bergamotengineutils.h"
#include "libbergamot_export.h"
#include <QDialog>
class BergamotEngineWidget;
/*!
 * \class BegamotEngineDialog
 * \inmodule TextTranslator
 * \inheaderfile begamotenginedialog.h
 */
class LIBBERGAMOT_EXPORT BegamotEngineDialog : public QDialog
{
    Q_OBJECT
public:
    /*!
     */
    explicit BegamotEngineDialog(QWidget *parent = nullptr);
    /*!
     */
    ~BegamotEngineDialog() override;

    /*!
     */
    void setSettingsInfo(const BergamotEngineUtils::SettingsInfo &info);
    /*!
     */
    [[nodiscard]] BergamotEngineUtils::SettingsInfo settingsInfo() const;

private:
    BergamotEngineWidget *const mBergamotEngineWidget;
};
