/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/
#pragma once

#include "kokoroinstalltexttospeech_export.h"
#include <QDialog>
#include <QStringList>
class QPushButton;
namespace TextEditTextToSpeech
{
class TextToSpeechKokoroInstallPythonWidget;
/*!
 * \class TextEditTextToSpeech::TextToSpeechKokoroInstallPythonDialog
 * \inmodule TextEditTextToSpeech
 * \inheaderfile texttospeechkokoroinstallpythondialog.h
 */
class KOKOROINSTALLTEXTTOSPEECH_EXPORT TextToSpeechKokoroInstallPythonDialog : public QDialog
{
    Q_OBJECT
public:
    /*!
     */
    explicit TextToSpeechKokoroInstallPythonDialog(QWidget *parent = nullptr);
    /*!
     */
    ~TextToSpeechKokoroInstallPythonDialog() override;

    /*!
     */
    void setModules(const QStringList &modules);
    /*!
     */
    void startInstall();

public Q_SLOTS:
    /*!
     */
    void reject() override;

private:
    TextToSpeechKokoroInstallPythonWidget *const mKokoroInstallPythonWidget;
    QPushButton *const mCloseButton;
};
}
