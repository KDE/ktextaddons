/*
  SPDX-FileCopyrightText: 2025-2026 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once
#include "textautogenerateollama_private_export.h"
#include <QWidget>
#include <TextAutoGenerateText/TextAutoGenerateManager>
class OllamaModelInstalledInfo;
class QLabel;
class QVBoxLayout;
class OllamaCommonNetworkUrlButton;
class TEXTAUTOGENERATEOLLAMA_TESTS_EXPORT OllamaModelInstalledInfoWidget : public QWidget
{
    Q_OBJECT
public:
    explicit OllamaModelInstalledInfoWidget(QWidget *parent = nullptr);
    ~OllamaModelInstalledInfoWidget() override;

    void setOllamaModelInstalledInfo(const OllamaModelInstalledInfo &info);

private:
    TEXTAUTOGENERATEOLLAMA_NO_EXPORT void changeFont(QLabel *label);
    TEXTAUTOGENERATEOLLAMA_NO_EXPORT void appendCategories(QStringList &lst,
                                                           TextAutoGenerateText::TextAutoGenerateManager::Category cat,
                                                           TextAutoGenerateText::TextAutoGenerateManager::Categories categories);
    QLabel *const mFamilyNameLabel;
    QLabel *const mParameterSizeLabel;
    QLabel *const mQuantizationLevelLabel;
    QLabel *const mModifiedAtLabel;
    QVBoxLayout *const mMainLayout;
    QWidget *mInfoWidget = nullptr;
    OllamaCommonNetworkUrlButton *const mNetworkUrlButton;
};
