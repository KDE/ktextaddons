/*
  SPDX-FileCopyrightText: 2025-2026 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "textautogeneratetextinstancesmanager.h"
#include "textautogeneratetextinstance.h"

#include "core/models/textautogeneratetextinstancemodel.h"
#include "core/textautogenerateengineloader.h"
#include "core/textautogeneratetextplugin.h"
#include "textautogeneratetextcore_debug.h"
#include "textautogeneratetextutils.h"
#include <KConfigGroup>
#include <KSharedConfig>
#include <QCoreApplication>
#include <kconfig_version.h>

using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateText;
namespace
{
// We want to save in own apps name
[[nodiscard]] KConfigGroup currentInstanceConfigGroup(const KSharedConfig::Ptr &config)
{
    KConfigGroup configGeneralGroup(config, u"General"_s);
    const QString appName = QCoreApplication::applicationName();
    if (appName.isEmpty()) {
        return configGeneralGroup;
    }
    return configGeneralGroup.group(appName);
}
}

TextAutoGenerateTextInstancesManager::TextAutoGenerateTextInstancesManager(TextAutoGenerateManager *manager, QObject *parent)
    : QObject{parent}
    , mTextAutoGenerateTextInstanceModel(new TextAutoGenerateTextInstanceModel(this))
    , mTextAutoGenerateEngineLoader(new TextAutoGenerateEngineLoader(this))
    , mManager(manager)
{
}

TextAutoGenerateTextInstancesManager::~TextAutoGenerateTextInstancesManager() = default;

bool TextAutoGenerateTextInstancesManager::isEmpty() const
{
    return mTextAutoGenerateTextInstanceModel->isEmpty();
}

TextAutoGenerateTextPlugin *TextAutoGenerateTextInstancesManager::textAutoGeneratePlugin() const
{
    if (mTextAutoGenerateTextInstanceModel->isEmpty()) {
        return nullptr;
    }
    return mTextAutoGenerateTextInstanceModel->currentPlugin();
}

void TextAutoGenerateTextInstancesManager::loadInstances()
{
    auto config = KSharedConfig::openConfig(TextAutoGenerateTextUtils::instanceConfigFileName());
    mTextAutoGenerateEngineLoader->loadPlugins();
    const QStringList instancesList = TextAutoGenerateTextUtils::instancesList(config);
    if (instancesList.isEmpty()) {
        return; // nothing to be done...
    }

    QList<TextAutoGenerateTextInstance *> lstInstances;
    for (const auto &group : instancesList) {
        const KConfigGroup configGroup(config, group);
        auto inst = new TextAutoGenerateTextInstance;
        inst->load(configGroup);

        if (auto client = mTextAutoGenerateEngineLoader->searchTextAutoGenerateTextClient(inst->pluginName()); !client) {
            qCWarning(TEXTAUTOGENERATETEXT_CORE_LOG) << " Impossible to create client " << inst->pluginName();
            delete inst;
        } else {
            if (auto plugin = client->createTextAutoGeneratePlugin(mManager, inst); !plugin) {
                qCWarning(TEXTAUTOGENERATETEXT_CORE_LOG) << " Impossible to create plugin for " << inst->pluginName();
                delete inst;
            } else {
                plugin->load(configGroup);
                connect(plugin, &TextAutoGenerateTextPlugin::configChanged, this, &TextAutoGenerateTextInstancesManager::saveInstances);
                inst->setPlugin(plugin);
                lstInstances.append(inst);
            }
        }
    }
    // qDebug() << " lstInstances " << lstInstances;
    setInstances(lstInstances);
    // Set current Instance after loading all instances. Otherwise we can'"t have default instance
    const KConfigGroup configGeneralGroup(config, u"General"_s);
    const KConfigGroup currentInstanceGroup = currentInstanceConfigGroup(config);
    // Fall back to the legacy global key for migration
    const QByteArray legacyCurrentInstance = configGeneralGroup.readEntry("currentInstance", QByteArray());
    setCurrentinstance(currentInstanceGroup.readEntry("currentInstance", legacyCurrentInstance));
}

void TextAutoGenerateTextInstancesManager::saveInstances()
{
    auto config = KSharedConfig::openConfig(TextAutoGenerateTextUtils::instanceConfigFileName());
    KConfigGroup currentInstanceGroup = currentInstanceConfigGroup(config);
    currentInstanceGroup.writeEntry("currentInstance", currentInstance());

    const auto instanceList = TextAutoGenerateTextUtils::instancesList(config);
    for (const auto &group : instanceList) {
        config->deleteGroup(group);
    }

    const QList<TextAutoGenerateTextInstance *> instanceLst = instances();
    for (int i = 0; i < instanceLst.count(); ++i) {
        KConfigGroup group = config->group(u"Instance #%1"_s.arg(i));
        instanceLst.at(i)->save(group);
    }
#if KCONFIG_VERSION >= QT_VERSION_CHECK(6, 33, 0)
    config->syncNow();
#else
    config->sync();
#endif
}

TextAutoGenerateTextInstanceModel *TextAutoGenerateTextInstancesManager::textAutoGenerateTextInstanceModel() const
{
    return mTextAutoGenerateTextInstanceModel;
}

bool TextAutoGenerateTextInstancesManager::isCurrentInstance(const QByteArray &instanceUuid) const
{
    return currentInstance() == instanceUuid;
}

QStringList TextAutoGenerateTextInstancesManager::instanceDisplayNames() const
{
    return mTextAutoGenerateTextInstanceModel->instanceDisplayNames();
}

TextAutoGenerateTextInstancesManager::InstanceFilter TextAutoGenerateTextInstancesManager::instanceFilter() const
{
    return mInstanceFilter;
}

void TextAutoGenerateTextInstancesManager::setInstanceFilter(InstanceFilter newInstanceFilter)
{
    if (mInstanceFilter != newInstanceFilter) {
        mInstanceFilter = newInstanceFilter;
        Q_EMIT instanceFilterChanged();
    }
}

QList<TextAutoGenerateTextInstance *> TextAutoGenerateTextInstancesManager::instances() const
{
    return mTextAutoGenerateTextInstanceModel->textInstances();
}

void TextAutoGenerateTextInstancesManager::setInstances(const QList<TextAutoGenerateTextInstance *> &newInstances)
{
    mTextAutoGenerateTextInstanceModel->setTextInstances(newInstances);
}

void TextAutoGenerateTextInstancesManager::deleteInstance(const QByteArray &uuid)
{
    mTextAutoGenerateTextInstanceModel->removeInstance(uuid);
}

void TextAutoGenerateTextInstancesManager::addInstance(TextAutoGenerateTextInstance *instance)
{
    mTextAutoGenerateTextInstanceModel->addInstance(instance);
}

QByteArray TextAutoGenerateTextInstancesManager::currentInstance() const
{
    return mTextAutoGenerateTextInstanceModel->currentInstance();
}

void TextAutoGenerateTextInstancesManager::setCurrentinstance(const QByteArray &newCurrentinstance)
{
    mTextAutoGenerateTextInstanceModel->setCurrentInstance(newCurrentinstance);
}

TextAutoGenerateEngineLoader *TextAutoGenerateTextInstancesManager::textAutoGenerateEngineLoader() const
{
    return mTextAutoGenerateEngineLoader;
}

bool TextAutoGenerateTextInstancesManager::hasAtLeastALocalInstance() const
{
    return mTextAutoGenerateTextInstanceModel->hasAtLeastALocalInstance();
}

#include "moc_textautogeneratetextinstancesmanager.cpp"
