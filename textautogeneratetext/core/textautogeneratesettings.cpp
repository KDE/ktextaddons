/*
  SPDX-FileCopyrightText: 2025-2026 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "textautogeneratesettings.h"
#include <KConfigGroup>
#include <KLocalizedString>
#include <KSharedConfig>
#include <kconfig_version.h>

using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateText;
TextAutoGenerateSettings::TextAutoGenerateSettings() = default;

TextAutoGenerateSettings::~TextAutoGenerateSettings() = default;

QString TextAutoGenerateSettings::systemPrompt() const
{
    return mSystemPrompt;
}

void TextAutoGenerateSettings::setSystemPrompt(const QString &newSystemPrompt)
{
    if (mSystemPrompt != newSystemPrompt) {
        mSystemPrompt = newSystemPrompt;
        save();
    }
}

void TextAutoGenerateSettings::save()
{
    KConfigGroup myGroupUi(KSharedConfig::openStateConfig(), u"General"_s);
    myGroupUi.writeEntry("systemPrompt", mSystemPrompt);
#if KCONFIG_VERSION >= QT_VERSION_CHECK(6, 33, 0)
    myGroupUi.syncNow();
#else
    myGroupUi.sync();
#endif
}

void TextAutoGenerateSettings::load()
{
    const KConfigGroup myGroupUi(KSharedConfig::openStateConfig(), u"General"_s);
    mSystemPrompt = myGroupUi.readEntry("systemPrompt", defaultPrompt());
}

QString TextAutoGenerateSettings::defaultPrompt()
{
    const QString prompt = i18n(
        "You are an AI assistant. "
        "Be helpful, professional, and courteous. Do not give inaccurate "
        "information.");
    return prompt;
}
