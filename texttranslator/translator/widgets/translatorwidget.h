/*

  SPDX-FileCopyrightText: 2012-2026 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "texttranslator_export.h"
#include <QPlainTextEdit>
namespace TextTranslator
{
/*!
 * \class TextTranslator::TranslatorTextEdit
 * \inheaderfile TextTranslator/TranslatorTextEdit
 * \inmodule TextTranslator
 * \brief Plain text editor with translation support.
 * \author Laurent Montel <montel@kde.org>
 */
class TEXTTRANSLATOR_EXPORT TranslatorTextEdit : public QPlainTextEdit
{
    Q_OBJECT
public:
    /*!
     */
    explicit TranslatorTextEdit(QWidget *parent = nullptr);

Q_SIGNALS:
    /*!
     */
    void translateText();

protected:
    /*!
     */
    void dropEvent(QDropEvent *) override;
};

/*!
 * \class TextTranslator::TranslatorWidget
 * \inheaderfile TextTranslator/TranslatorWidget
 * \inmodule TextTranslator
 * \brief Complete translator widget with UI controls.
 * \author Laurent Montel <montel@kde.org>
 */
class TEXTTRANSLATOR_EXPORT TranslatorWidget : public QWidget
{
    Q_OBJECT
public:
    /*!
     */
    explicit TranslatorWidget(QWidget *parent = nullptr);
    /*!
     */
    explicit TranslatorWidget(const QString &text, QWidget *parent = nullptr);
    /*!
     */
    ~TranslatorWidget() override;

    /*!
     */
    void setTextToTranslate(const QString &);
    /*!
     */
    void writeConfig();
    /*!
     */
    void readConfig();
    /*!
     */
    void setStandalone(bool b);

    /*!
     */
    void slotTranslate();
    /*!
     */
    void slotCloseWidget();

    /*!
     */
    void disableMessageBox();

private:
    TEXTTRANSLATOR_NO_EXPORT void slotFromLanguageChanged(int, bool initialize = false);
    TEXTTRANSLATOR_NO_EXPORT void slotTextChanged();
    TEXTTRANSLATOR_NO_EXPORT void slotInvertLanguage();
    TEXTTRANSLATOR_NO_EXPORT void slotClear();
    TEXTTRANSLATOR_NO_EXPORT void slotTranslateDone();
    TEXTTRANSLATOR_NO_EXPORT void slotTranslateFailed(const QString &message);
    TEXTTRANSLATOR_NO_EXPORT void slotDebug();
    TEXTTRANSLATOR_NO_EXPORT void slotConfigChanged();

protected:
    /*!
     */
    bool event(QEvent *e) override;

Q_SIGNALS:
    /*!
     */
    void toolsWasClosed();

private:
    TEXTTRANSLATOR_NO_EXPORT void init();
    TEXTTRANSLATOR_NO_EXPORT void switchEngine();
    TEXTTRANSLATOR_NO_EXPORT void loadEngineSettings();
    TEXTTRANSLATOR_NO_EXPORT void updatePlaceHolder();
    TEXTTRANSLATOR_NO_EXPORT void slotLanguagesChanged();
    class TranslatorWidgetPrivate;
    std::unique_ptr<TranslatorWidgetPrivate> const d;
};
}
