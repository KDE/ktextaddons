/*
  SPDX-FileCopyrightText: 2026 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include "textautogeneratetextmcpprotocolcore_export.h"
#include <QAbstractListModel>
#include <TextAutoGenerateTextMcpProtocolCore/McpServer>
namespace TextAutoGenerateTextMcpProtocolCore
{
/*!
 * \class TextAutoGenerateTextMcpProtocolCore::McpServerModel
 * \brief The McpServerModel class
 * \author Laurent Montel <montel@kde.org>
 * \inmodule TextAutoGenerateTextMcpProtocolCore
 * \inheaderfile TextAutoGenerateTextMcpProtocolCore/McpServerModel
 */
class TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT McpServerModel : public QAbstractListModel
{
    Q_OBJECT
public:
    /*!
     */
    enum MCPServerRoles : uint16_t {
        Name = Qt::UserRole + 1,
        Enabled,
        Identifier,
        ServerType,
        IconName,
        Icon,
        ConfigModule,
    };
    /*!
     * Constructs a new McpServerModel object.
     * \param parent The parent QObject
     */
    explicit McpServerModel(QObject *parent = nullptr);
    /*!
     * Destroys the McpServerModel object.
     */
    ~McpServerModel() override;

    /*!
     * Returns the number of rows in the model.
     * \return The row count
     */
    [[nodiscard]] int rowCount(const QModelIndex & = {}) const override;
    /*!
     * Returns the data at the given index for the specified role.
     * \param index The model index
     * \param role The data role
     * \return The data value
     */
    [[nodiscard]] QVariant data(const QModelIndex &index, int role) const override;
    /*!
     * Sets the data at the given index for the specified role.
     * \param index The model index
     * \param value The value to set
     * \param role The data role
     * \return true if successful, false otherwise
     */
    [[nodiscard]] bool setData(const QModelIndex &index, const QVariant &value, int role) override;
    /*!
     * Returns the flags for the given index.
     * \param index The model index
     * \return The item flags
     */
    [[nodiscard]] Qt::ItemFlags flags(const QModelIndex &index) const override;

    /*!
     * Returns the list of mcp servers in the model.
     * \return The list of TextAutoGenerateTextMcpServer pointers
     */
    [[nodiscard]] QList<McpServer> mcpServers() const;
    /*!
     * Sets the list of mcp servers in the model.
     * \param newServers The servers to set
     */
    void setMcpServers(QList<McpServer> newServers);

    /*!
     * Adds an instance to the model.
     * \param instance The instance to add
     */
    void addMcpServer(const McpServer &instance);
    /*!
     * Returns whether the model contains at least one enabled server.
     * \return true if a server is enabled, false otherwise
     */
    [[nodiscard]] bool hasEnabledServer() const;

    /*!
     * \brief removeMcpServer
     * \param identifier
     */
    void removeMcpServer(const QByteArray &identifier);

    /*!
     * \brief mcpServer
     * \param identifier
     * \return
     */
    [[nodiscard]] McpServer mcpServer(const QByteArray &identifier) const;

    /*!
     * \brief editMcpServer
     * \param server
     */
    void editMcpServer(const McpServer &server);

private:
    QList<McpServer> mMcpServers;
};
}
