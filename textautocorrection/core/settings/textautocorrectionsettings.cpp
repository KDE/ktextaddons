/*
  SPDX-FileCopyrightText: 2013-2026 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "textautocorrectionsettings.h"
#include <QTimer>
#include <kconfig_version.h>

using namespace TextAutoCorrectionCore;

TextAutoCorrectionSettings *TextAutoCorrectionSettings::mSelf = nullptr;

TextAutoCorrectionSettings *TextAutoCorrectionSettings::self()
{
    if (!mSelf) {
        mSelf = new TextAutoCorrectionSettings();
        mSelf->load();
    }

    return mSelf;
}

TextAutoCorrectionSettings::TextAutoCorrectionSettings()
    : mConfigSyncTimer(new QTimer(this))
{
    mConfigSyncTimer->setSingleShot(true);
    connect(mConfigSyncTimer, &QTimer::timeout, this, &TextAutoCorrectionSettings::slotSyncNow);
}

TextAutoCorrectionSettings::~TextAutoCorrectionSettings() = default;

void TextAutoCorrectionSettings::requestSync()
{
    if (!mConfigSyncTimer->isActive()) {
        mConfigSyncTimer->start(0);
    }
}

void TextAutoCorrectionSettings::slotSyncNow()
{
#if KCONFIG_VERSION >= QT_VERSION_CHECK(6, 33, 0)
    config()->syncNow();
#else
    config()->sync();
#endif
}

#include "moc_textautocorrectionsettings.cpp"
