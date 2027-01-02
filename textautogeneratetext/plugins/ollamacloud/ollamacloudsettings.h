/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once
#include "ollamacommonsettings.h"
#include "textautogenerateollamacloud_export.h"

class TEXTAUTOGENERATEOLLAMACLOUD_EXPORT OllamaCloudSettings : public OllamaCommonSettings
{
public:
    OllamaCloudSettings();
    ~OllamaCloudSettings() override;
};
