/*
   SPDX-FileCopyrightText: 2019-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "textgrammarcheckprivate_export.h"
#include <QList>
class QJsonObject;
namespace TextGrammarCheck
{
class GrammarError;
class TEXTGRAMMARCHECK_TESTS_EXPORT GrammalecteParser
{
public:
    GrammalecteParser();
    ~GrammalecteParser() = default;
    [[nodiscard]] QList<GrammarError> parseResult(const QJsonObject &obj) const;
};
}
