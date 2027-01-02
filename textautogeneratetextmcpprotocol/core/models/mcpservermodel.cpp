/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "mcpservermodel.h"
#include "textautogeneratetextmcpprotocol_core_debug.h"
#include <TextAutoGenerateTextMcpProtocolCore/McpServer>
#include <algorithm>

using namespace TextAutoGenerateTextMcpProtocolCore;
McpServerModel::McpServerModel(QObject *parent)
    : QAbstractListModel{parent}
{
}

McpServerModel::~McpServerModel() = default;

int McpServerModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return 0; // flat model
    }
    return mMcpServers.count();
}

bool McpServerModel::setData(const QModelIndex &idx, const QVariant &value, int role)
{
    if (!idx.isValid() || idx.row() < 0 || idx.row() >= mMcpServers.count()) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "ERROR: invalid index";
        return false;
    }
    const int id = idx.row();

    auto &server = mMcpServers[id];
    switch (role) {
    case Qt::CheckStateRole:
    case MCPServerRoles::Enabled:
        if (server.enabled() == value.toBool()) {
            return true;
        }
        server.setEnabled(value.toBool());
        Q_EMIT dataChanged(idx, idx, {MCPServerRoles::Enabled, Qt::CheckStateRole});
        return true;
    default:
        break;
    }
    return QAbstractListModel::setData(idx, value, role);
}

QVariant McpServerModel::data(const QModelIndex &index, int role) const
{
    if (index.row() < 0 || index.row() >= mMcpServers.count()) {
        return {};
    }
    const auto &server = mMcpServers[index.row()];
    switch (role) {
    case Qt::DisplayRole:
    case MCPServerRoles::Name:
        return server.name();
    case Qt::CheckStateRole:
        return server.enabled() ? Qt::Checked : Qt::Unchecked;
    case MCPServerRoles::Enabled:
        return server.enabled();
    case MCPServerRoles::Identifier:
        return server.identifier();
    case MCPServerRoles::ServerType:
        return McpServer::transportTypeI18n(server.transportType());
    case MCPServerRoles::IconName:
        return server.iconName();
    case MCPServerRoles::Icon:
        return server.icon();
    case MCPServerRoles::ConfigModule:
        return server.configModule();
    default:
        break;
    }
    return {};
}

QList<McpServer> McpServerModel::mcpServers() const
{
    return mMcpServers;
}

void McpServerModel::editMcpServer(const McpServer &server)
{
    const auto matchesUuid = [&](const McpServer &s) {
        return s.identifier() == server.identifier();
    };
    if (const auto answerIt = std::find_if(mMcpServers.constBegin(), mMcpServers.constEnd(), matchesUuid); answerIt != mMcpServers.constEnd()) {
        const qsizetype i = std::distance(mMcpServers.constBegin(), answerIt);
        mMcpServers[i] = server;
        const QModelIndex index = createIndex(static_cast<int>(i), 0);
        Q_EMIT dataChanged(index,
                           index,
                           {
                               Qt::DisplayRole,
                               Qt::CheckStateRole,
                               MCPServerRoles::ServerType,
                               MCPServerRoles::Name,
                               MCPServerRoles::Enabled,
                               MCPServerRoles::Identifier,
                               MCPServerRoles::IconName,
                               MCPServerRoles::Icon,
                           });
    } else {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Server not found for identifier:" << server.identifier();
    }
}

void McpServerModel::addMcpServer(const McpServer &server)
{
    beginInsertRows(QModelIndex(), mMcpServers.count(), mMcpServers.count());
    mMcpServers.append(server);
    endInsertRows();
}

void McpServerModel::setMcpServers(QList<McpServer> newServers)
{
    beginResetModel();
    mMcpServers = std::move(newServers);
    endResetModel();
}

McpServer McpServerModel::mcpServer(const QByteArray &identifier) const
{
    if (identifier.isEmpty()) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Empty identifier it's a bug";
        return {};
    }
    const auto matchesIdentifier = [&](const McpServer &msg) {
        return msg.identifier() == identifier;
    };
    if (const auto it = std::find_if(mMcpServers.begin(), mMcpServers.end(), matchesIdentifier); it != mMcpServers.end()) {
        return *it;
    }
    return {};
}

bool McpServerModel::hasEnabledServer() const
{
    return std::any_of(mMcpServers.cbegin(), mMcpServers.cend(), [](const McpServer &server) {
        return server.enabled();
    });
}

void McpServerModel::removeMcpServer(const QByteArray &identifier)
{
    if (identifier.isEmpty()) {
        return;
    }
    const auto matchesIdentifier = [&](const McpServer &msg) {
        return msg.identifier() == identifier;
    };
    if (const auto it = std::find_if(mMcpServers.cbegin(), mMcpServers.cend(), matchesIdentifier); it != mMcpServers.cend()) {
        const qsizetype i = std::distance(mMcpServers.cbegin(), it);
        beginRemoveRows(QModelIndex(), static_cast<int>(i), static_cast<int>(i));
        mMcpServers.removeAt(i);
        endRemoveRows();
    }
}

Qt::ItemFlags McpServerModel::flags(const QModelIndex &index) const
{
    if (!index.isValid()) {
        return Qt::NoItemFlags;
    }

    return Qt::ItemIsUserCheckable | QAbstractListModel::flags(index);
}

#include "moc_mcpservermodel.cpp"
