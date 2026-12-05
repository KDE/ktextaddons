/*
  SPDX-FileCopyrightText: 2023-2026 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
  code based on kdenlive
*/

#include "needupdateversionutils.h"
#include "config-textaddonswidgets.h"
#include <KConfigGroup>
#include <KSharedConfig>
#include <kconfig_version.h>

#include <QRegularExpression>

using namespace Qt::Literals::StringLiterals;

TextAddonsWidgets::NeedUpdateVersionUtils::ObsoleteVersion TextAddonsWidgets::NeedUpdateVersionUtils::obsoleteVersionStatus(const QString &str,
                                                                                                                            QDate currentDate)
{
    static const QRegularExpression regular{u"\\((.*)\\)"_s};
    QRegularExpressionMatch match;
    QStringView captured;
    if (str.contains(regular, &match)) {
        captured = match.capturedView(1);
    } else {
        captured = str;
    }
    if (!captured.isEmpty()) {
        if (const QList<QStringView> version = captured.split(u'.'); version.size() > 2) {
            bool ok;
            int year = version.at(0).toInt(&ok);
            if (ok) {
                const int month = version.at(1).toInt(&ok);
                if (ok) {
                    if (year < 100) {
                        year += 2000;
                    }
                    if (const QDate releaseDate = QDate(year, month, 1); releaseDate.isValid()) {
                        if (currentDate > releaseDate.addMonths(6)) {
                            if (currentDate > releaseDate.addYears(1)) {
                                return TextAddonsWidgets::NeedUpdateVersionUtils::ObsoleteVersion::OlderThan12Months;
                            }
                            return TextAddonsWidgets::NeedUpdateVersionUtils::ObsoleteVersion::OlderThan6Months;
                        }
                    }
                }
            }
        }
    } else {
        return TextAddonsWidgets::NeedUpdateVersionUtils::ObsoleteVersion::Unknown;
    }
    return TextAddonsWidgets::NeedUpdateVersionUtils::ObsoleteVersion::NotObsoleteYet;
}

void TextAddonsWidgets::NeedUpdateVersionUtils::disableCheckVersion()
{
    const KSharedConfig::Ptr config = KSharedConfig::openConfig();
    KConfigGroup group(config, u"Check Version"_s);
    group.writeEntry("checkerVersionEnabled", false);
#if KCONFIG_VERSION >= QT_VERSION_CHECK(6, 33, 0)
    group.syncNow();
#else
    group.sync();
#endif
}

bool TextAddonsWidgets::NeedUpdateVersionUtils::checkVersion()
{
#if ENABLE_WARN_OUTDATED
    const KSharedConfig::Ptr config = KSharedConfig::openConfig();
    const KConfigGroup group(config, u"Check Version"_s);
    return group.readEntry("checkerVersionEnabled", true);
#else
    return false;
#endif
}

QDate TextAddonsWidgets::NeedUpdateVersionUtils::compileDate()
{
    // __DATE__ pads a single-digit day with a space ("Jun  3 2026"), so simplify whitespace
    // and use a single "d" which accepts both one and two digit days.
    return QDate::fromString(QStringLiteral(__DATE__).simplified(), u"MMM d yyyy"_s);
}
