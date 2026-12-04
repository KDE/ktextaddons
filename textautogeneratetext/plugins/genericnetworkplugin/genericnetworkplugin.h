/*
  SPDX-FileCopyrightText: 2025-2026 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <TextAutoGenerateText/TextAutoGenerateTextPlugin>
#include <TextAutoGenerateText/TextAutoGenerateTextPluginConfigure>
class GenericNetworkSettings;
class GenericNetworkManager;
class GenericNetworkPlugin : public TextAutoGenerateText::TextAutoGenerateTextPlugin, public TextAutoGenerateText::TextAutoGenerateTextPluginConfigure
{
    Q_OBJECT
    Q_INTERFACES(TextAutoGenerateText::TextAutoGenerateTextPluginConfigure)
public:
    explicit GenericNetworkPlugin(TextAutoGenerateText::TextAutoGenerateTextInstance *instance,
                                  TextAutoGenerateText::TextAutoGenerateManager *manager,
                                  QObject *parent = nullptr);
    ~GenericNetworkPlugin() override;

    [[nodiscard]] QString engineName() const override;
    [[nodiscard]] QString name() const;
    [[nodiscard]] QString translatedPluginName() const override;

    void showConfigureDialog(QWidget *parentWidget) override;

    void load(const KConfigGroup &config) override;
    void save(KConfigGroup &config) override;

    [[nodiscard]] QString displayName() const override;
    void setDisplayName(const QString &newName) override;

    [[nodiscard]] QString currentModel() const override;
    void setCurrentModel(const QString &) override;

    [[nodiscard]] TextAutoGenerateText::TextAutoGenerateTextPlugin::EngineType engineType() const override;

    void remove() override;

    [[nodiscard]] bool hasVisionSupport() const override;
    [[nodiscard]] bool hasToolsSupport() const override;
    [[nodiscard]] bool hasOcrSupport() const override;
    [[nodiscard]] bool hasAudioSupport() const override;
    [[nodiscard]] bool hasThinkSupport() const override;
    [[nodiscard]] QString thinkingLevel() const override;
    void setThinkingLevel(const QString &level) override;
    [[nodiscard]] QList<std::pair<QString, QString>> thinkingLevels() const override;
    [[nodiscard]] bool hasSystemMessageSupport() const override;
    [[nodiscard]] bool hasTextOnlySupport() const override;

    [[nodiscard]] QString passwordServiceName() const;

    void askToAssistant(const QString &msg) override;
    [[nodiscard]] TextAutoGenerateText::TextAutoGenerateReply *chatCompletion(const TextAutoGenerateText::TextAutoGenerateTextRequest &request) override;

protected:
    void sendToAssistant(const SendToAssistantInfo &info) override;

Q_SIGNALS:
    void loadApiKeyDone();

private:
    void removeApiKey();
    void loadApiKey();
    GenericNetworkSettings *const mSettings;
    GenericNetworkManager *const mGenericManager;
};
