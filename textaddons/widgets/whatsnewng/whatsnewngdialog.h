/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/
#pragma once

#include "textaddonswidgets_export.h"

#include <QDialog>
#include <QList>

class KAboutRelease;

namespace TextAddonsWidgets
{
class WhatsNewNgWidget;
/*!
 * \class TextAddonsWidgets::WhatsNewNgDialog
 * \inmodule TextAddonsWidgets
 * \inheaderfile TextAddonsWidgets/WhatsNewNgDialog
 *
 * \brief The WhatsNewNgDialog class
 * \author Laurent Montel <montel@kde.org>
 */
class TEXTADDONSWIDGETS_EXPORT WhatsNewNgDialog : public QDialog
{
    Q_OBJECT
public:
    /*!
     * \brief Constructor for WhatsNewDialogNg
     * \param parent The parent widget
     * \param applicationName The name of the application
     */
    explicit WhatsNewNgDialog(const QString &applicationName, QWidget *parent = nullptr);
    /*!
     * \brief Constructor for WhatsNewDialogNg
     * \param parent The parent widget
     */
    explicit WhatsNewNgDialog(QWidget *parent = nullptr);
    /*!
     * \brief Destructor for WhatsNewDialog
     */
    ~WhatsNewNgDialog() override;

    /*!
     * \brief setReleases
     * \param info
     */
    void setReleases(const QList<KAboutRelease> &info);

private:
    TEXTADDONSWIDGETS_NO_EXPORT void initialize();
    WhatsNewNgWidget *const mWhatsNewWidget;
};
}
