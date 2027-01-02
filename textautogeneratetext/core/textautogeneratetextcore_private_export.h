/*  This file is part of the KDE project
    SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

    SPDX-License-Identifier: LGPL-2.0-or-later
*/

#pragma once

#include "textautogeneratetextcore_export.h"

/* Classes which are exported only for unit tests */
#ifdef BUILD_TESTING
#ifndef TEXTAUTOGENERATETEXTCORE_TESTS_EXPORT
#define TEXTAUTOGENERATETEXTCORE_TESTS_EXPORT TEXTAUTOGENERATETEXTCORE_EXPORT
#endif
#else /* not compiling tests */
#define TEXTAUTOGENERATETEXTCORE_TESTS_EXPORT
#endif
