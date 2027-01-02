/*
  SPDX-FileCopyrightText: 2025-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "textautogeneratetextinstancemodel.h"
#include "core/textautogeneratetextplugin.h"
#include "textautogeneratetextcore_debug.h"
#include "textautogeneratetextinstance.h"

using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateText;
TextAutoGenerateTextInstanceModel::TextAutoGenerateTextInstanceModel(QObject *parent)
    : QAbstractListModel{parent}
{
}

TextAutoGenerateTextInstanceModel::~TextAutoGenerateTextInstanceModel()
{
    qDeleteAll(mTextInstances);
}

int TextAutoGenerateTextInstanceModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return 0; // flat model
    }
    return mTextInstances.count();
}

bool TextAutoGenerateTextInstanceModel::setData(const QModelIndex &idx, const QVariant &value, int role)
{
    if (!idx.isValid() || idx.row() < 0 || idx.row() >= mTextInstances.count()) {
        qCWarning(TEXTAUTOGENERATETEXT_CORE_LOG) << "ERROR: invalid index";
        return false;
    }
    const int id = idx.row();
    const auto &instance = mTextInstances[id];
    switch (role) {
    case Qt::CheckStateRole:
    case InstanceRoles::Enabled:
        instance->setEnabled(value.toBool());
        Q_EMIT dataChanged(idx, idx, {InstanceRoles::Enabled});
        return true;
    default:
        break;
    }
    return QAbstractListModel::setData(idx, value, role);
}

QVariant TextAutoGenerateTextInstanceModel::data(const QModelIndex &index, int role) const
{
    if (index.row() < 0 || index.row() >= mTextInstances.count()) {
        return {};
    }
    const auto &instance = mTextInstances[index.row()];
    switch (role) {
    case Qt::DisplayRole:
    case InstanceRoles::Name:
        return instance->displayName();
    case InstanceRoles::PluginName:
        return instance->pluginName();
    case InstanceRoles::Uuid:
        return instance->instanceUuid();
    case InstanceRoles::PluginIdentifier:
        return instance->pluginIdentifier();
    case InstanceRoles::Plugin:
        return QVariant::fromValue(instance->plugin());
    case Qt::CheckStateRole:
        return instance->enabled() ? Qt::Checked : Qt::Unchecked;
    case InstanceRoles::Enabled:
        return instance->enabled();
    case InstanceRoles::IsDefault:
        return !instance->instanceUuid().isEmpty() && !mCurrentinstance.isEmpty() && (instance->instanceUuid() == mCurrentinstance) && instance->enabled();
    case InstanceRoles::TranslatedPluginName:
        return instance->plugin()->translatedPluginName();
    case InstanceRoles::IsLocalServer:
        return instance->plugin()->isLocalServer();
    default:
        break;
    }
    return {};
}

QStringList TextAutoGenerateTextInstanceModel::instanceDisplayNames() const
{
    QStringList lstDisplayNames;
    lstDisplayNames.reserve(mTextInstances.size());
    for (const auto &inst : mTextInstances) {
        lstDisplayNames.append(inst->displayName());
    }
    return lstDisplayNames;
}

QList<TextAutoGenerateTextInstance *> TextAutoGenerateTextInstanceModel::textInstances() const
{
    return mTextInstances;
}

void TextAutoGenerateTextInstanceModel::setTextInstances(const QList<TextAutoGenerateTextInstance *> &newTextInstances)
{
    beginResetModel();
    qDeleteAll(mTextInstances);
    mTextInstances.clear();
    mTextInstances = newTextInstances;
    for (const auto &inst : std::as_const(mTextInstances)) {
        connectPlugin(inst);
    }
    endResetModel();
}

void TextAutoGenerateTextInstanceModel::connectPlugin(TextAutoGenerateTextInstance *instance)
{
    auto plugin = instance->plugin();
    if (!plugin) {
        return;
    }
    // Plugin config (e.g. server url) can change isLocalServer()
    connect(plugin, &TextAutoGenerateTextPlugin::configChanged, this, [this, plugin]() {
        const auto it = std::find_if(mTextInstances.constBegin(), mTextInstances.constEnd(), [plugin](TextAutoGenerateTextInstance *instance) {
            return instance->plugin() == plugin;
        });
        if (it != mTextInstances.constEnd()) {
            const auto idx = index(std::distance(mTextInstances.constBegin(), it), 0);
            Q_EMIT dataChanged(idx, idx, {InstanceRoles::IsLocalServer});
        }
    });
}

bool TextAutoGenerateTextInstanceModel::isEmpty() const
{
    if (mTextInstances.isEmpty()) {
        return true;
    }
    for (const auto &inst : mTextInstances) {
        if (inst->enabled()) {
            return false;
        }
    }
    return true;
}

QByteArray TextAutoGenerateTextInstanceModel::currentInstance() const
{
    return mCurrentinstance;
}

bool TextAutoGenerateTextInstanceModel::hasAtLeastALocalInstance() const
{
    return std::any_of(mTextInstances.cbegin(), mTextInstances.cend(), [](TextAutoGenerateTextInstance *instance) {
        const auto plugin = instance->plugin();
        return instance->enabled() && plugin && plugin->isLocalServer();
    });
}

void TextAutoGenerateTextInstanceModel::setCurrentInstance(const QByteArray &newCurrentinstance)
{
    if (mCurrentinstance != newCurrentinstance) {
        const auto matchesUuid = [&](TextAutoGenerateTextInstance *instance) {
            return instance->instanceUuid() == newCurrentinstance;
        };
        const auto answerIt = std::find_if(mTextInstances.constBegin(), mTextInstances.constEnd(), matchesUuid);

        // Notify for old current instance row before changing state
        const auto notifyRow = [&](const QByteArray &uuid) {
            const auto it = std::find_if(mTextInstances.constBegin(), mTextInstances.constEnd(), [&](TextAutoGenerateTextInstance *instance) {
                return instance->instanceUuid() == uuid;
            });
            if (it != mTextInstances.constEnd()) {
                const int row = std::distance(mTextInstances.constBegin(), it);
                const auto idx = index(row, 0);
                Q_EMIT dataChanged(idx, idx, {InstanceRoles::IsDefault});
            }
        };

        if (answerIt == mTextInstances.constEnd()) {
            // If we don't find it. => clear it.
            const QByteArray oldInstance = mCurrentinstance;
            mCurrentinstance.clear();
            notifyRow(oldInstance);
            return;
        }
        notifyRow(mCurrentinstance);
        mCurrentinstance = newCurrentinstance;
        const int newRow = std::distance(mTextInstances.constBegin(), answerIt);
        const auto newIdx = index(newRow, 0);
        Q_EMIT dataChanged(newIdx, newIdx, {InstanceRoles::IsDefault});
    }
}

TextAutoGenerateTextPlugin *TextAutoGenerateTextInstanceModel::currentPlugin() const
{
    if (isEmpty()) {
        return nullptr;
    }
    if (mCurrentinstance.isEmpty()) {
        // Fall back to first enable instance
        for (const auto &inst : mTextInstances) {
            if (inst->enabled()) {
                return inst->plugin();
            }
        }
        return nullptr;
    }
    const auto matchesUuid = [&](TextAutoGenerateTextInstance *instance) {
        return (instance->instanceUuid() == mCurrentinstance) && instance->enabled();
    };
    if (const auto answerIt = std::find_if(mTextInstances.constBegin(), mTextInstances.constEnd(), matchesUuid); answerIt != mTextInstances.constEnd()) {
        return (*answerIt)->plugin();
    }
    // Fall back to first enable instance
    for (const auto &inst : mTextInstances) {
        if (inst->enabled()) {
            return inst->plugin();
        }
    }
    return nullptr;
}

void TextAutoGenerateTextInstanceModel::addInstance(TextAutoGenerateTextInstance *instance)
{
    beginInsertRows(QModelIndex(), mTextInstances.count(), mTextInstances.count());
    mTextInstances.append(instance);
    connectPlugin(instance);
    endInsertRows();
}

void TextAutoGenerateTextInstanceModel::removeInstance(const QByteArray &uuid)
{
    const auto matchesUuid = [&](TextAutoGenerateTextInstance *instance) {
        return instance->instanceUuid() == uuid;
    };
    if (const auto answerIt = std::find_if(mTextInstances.constBegin(), mTextInstances.constEnd(), matchesUuid); answerIt != mTextInstances.constEnd()) {
        const int i = std::distance(mTextInstances.constBegin(), answerIt);
        beginRemoveRows(QModelIndex(), i, i);
        auto instance = mTextInstances.at(i);
        mTextInstances.removeAt(i);
        endRemoveRows();
        if (auto plugin = instance->plugin()) {
            plugin->remove();
        }
        delete instance;
    }
}

TextAutoGenerateTextPlugin *TextAutoGenerateTextInstanceModel::editInstance(const QByteArray &uuid)
{
    const auto matchesUuid = [&](TextAutoGenerateTextInstance *instance) {
        return instance->instanceUuid() == uuid;
    };
    if (const auto answerIt = std::find_if(mTextInstances.constBegin(), mTextInstances.constEnd(), matchesUuid); answerIt != mTextInstances.constEnd()) {
        const int i = std::distance(mTextInstances.constBegin(), answerIt);
        return mTextInstances.at(i)->plugin();
    }
    qCWarning(TEXTAUTOGENERATETEXT_CORE_LOG) << "Instance not found for uuid:" << uuid;
    return nullptr;
}

Qt::ItemFlags TextAutoGenerateTextInstanceModel::flags(const QModelIndex &index) const
{
    if (!index.isValid()) {
        return Qt::NoItemFlags;
    }
    return Qt::ItemIsUserCheckable | QAbstractListModel::flags(index);
}

QHash<int, QByteArray> TextAutoGenerateTextInstanceModel::roleNames() const
{
    auto roles = QAbstractListModel::roleNames();
    roles.insert(Name, "name"_ba);
    roles.insert(PluginName, "pluginname"_ba);
    roles.insert(PluginIdentifier, "pluginidentifier"_ba);
    roles.insert(Uuid, "uuid"_ba);
    roles.insert(Enabled, "enabled"_ba);
    roles.insert(IsDefault, "isdefault"_ba);
    roles.insert(TranslatedPluginName, "translatedpluginname"_ba);
    roles.insert(IsLocalServer, "islocalserver"_ba);
    return roles;
}

#include "moc_textautogeneratetextinstancemodel.cpp"
