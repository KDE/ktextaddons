/*
  SPDX-FileCopyrightText: 2023-2026 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once
#include "libbergamot_export.h"
#include <QList>
#include <QString>
class QDebug;

namespace BergamotEngineUtils
{
[[nodiscard]] LIBBERGAMOT_EXPORT QString defaultBergamotRepository();
[[nodiscard]] LIBBERGAMOT_EXPORT QString groupName();
[[nodiscard]] LIBBERGAMOT_EXPORT QString coreNumberKey();
[[nodiscard]] LIBBERGAMOT_EXPORT QString memoryByThreadKey();
[[nodiscard]] LIBBERGAMOT_EXPORT QString storageLanguagePath();
[[nodiscard]] LIBBERGAMOT_EXPORT QString useLocalCacheKey();
[[nodiscard]] LIBBERGAMOT_EXPORT QString adaptLangIdentifier(const QString &str);

/*!
 * \class BergamotEngineUtils::LanguageInstalled
 * \inmodule TextTranslator
 * \inheaderfile bergamotengineutils.h
 */
struct LIBBERGAMOT_EXPORT LanguageInstalled {
    /*!
     */
    QString from;
    /*!
     */
    QString to;
    /*!
     */
    QString shortName;
    /*!
     */
    QString absoluteLanguageModelPath;
    /*!
     */
    int version = -1;
    /*!
     */
    [[nodiscard]] bool operator==(const LanguageInstalled &other) const;
};

[[nodiscard]] LIBBERGAMOT_EXPORT QVector<LanguageInstalled> languageLocallyStored(const QString &path = {});

/* Paths to the files slimt needs in order to load a language model. */
/*!
 * \class BergamotEngineUtils::ModelFiles
 * \inmodule TextTranslator
 * \inheaderfile bergamotengineutils.h
 */
struct LIBBERGAMOT_EXPORT ModelFiles {
    /*!
     */
    QString model;
    /*!
     */
    QString vocabulary;
    /*!
     */
    QString shortlist;
    /*!
     */
    QString ssplit;
    /*!
     */
    [[nodiscard]] bool isValid() const;
    /*!
     */
    [[nodiscard]] bool operator==(const ModelFiles &other) const;
};

[[nodiscard]] LIBBERGAMOT_EXPORT ModelFiles modelFiles(const QString &modelDirectory);

/*!
 * \class BergamotEngineUtils::SettingsInfo
 * \inmodule TextTranslator
 * \inheaderfile bergamotengineutils.h
 */
struct LIBBERGAMOT_EXPORT SettingsInfo {
    /*!
     */
    void loadSettingsInfo();
    /*!
     */
    void saveSettingsInfo();

    /*!
     */
    int numberOfThread = 0;
    /*!
     */
    int memoryByThread = 64;
    /*!
     */
    bool useLocalCache = false;
};
}

LIBBERGAMOT_EXPORT QDebug operator<<(QDebug d, const BergamotEngineUtils::LanguageInstalled &t);
Q_DECLARE_TYPEINFO(BergamotEngineUtils::LanguageInstalled, Q_RELOCATABLE_TYPE);

LIBBERGAMOT_EXPORT QDebug operator<<(QDebug d, const BergamotEngineUtils::ModelFiles &t);
Q_DECLARE_TYPEINFO(BergamotEngineUtils::ModelFiles, Q_RELOCATABLE_TYPE);
