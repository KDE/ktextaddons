/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#pragma once

#include "kokoroinstalltexttospeech_export.h"
#include <KMessageWidget>

namespace TextEditTextToSpeech
{
/*!
 * \class TextEditTextToSpeech::TextToSpeechKokoroInstallMessageWidget
 * \inmodule TextEditTextToSpeech
 * \inheaderfile texttospeechkokoroinstallmessagewidget.h
 */
class KOKOROINSTALLTEXTTOSPEECH_EXPORT TextToSpeechKokoroInstallMessageWidget : public KMessageWidget
{
    Q_OBJECT
public:
    /*!
     */
    explicit TextToSpeechKokoroInstallMessageWidget(QWidget *parent = nullptr);
    /*!
     */
    ~TextToSpeechKokoroInstallMessageWidget() override;

    /*!
     */
    void setMissingPackages(const QStringList &list);
Q_SIGNALS:
    /*!
     */
    void installPackages(const QStringList &list);

private:
    QStringList mMissingPackages;
};

}
