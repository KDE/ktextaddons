/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include "textautogeneratetextmcpprotocolcore_export.h"
#include <QJsonObject>
#include <QString>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolError>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolUtils>
#include <optional>
class QDebug;
namespace TextAutoGenerateTextMcpProtocolCore
{
/*!
 * \class TextAutoGenerateTextMcpProtocolCore::McpProtocolDetailedTask
 * \inmodule TextAutoGenerateTextMcpProtocolCore
 * \inheaderfile TextAutoGenerateTextMcpProtocolCore/McpProtocolDetailedTask
 *
 * Task of the tasks extension ("io.modelcontextprotocol/tasks", protocol 2026-07-28).
 * Fields are at top level of the result of a request continued as a task (resultType "task"),
 * of the "tasks/get" result and of the "notifications/tasks" params.
 * Depending on status(), it contains the final result(), the error() or the inputRequests().
 */
class TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT McpProtocolDetailedTask
{
public:
    /*!
     */
    McpProtocolDetailedTask();

    /*!
     */
    [[nodiscard]] bool operator==(const McpProtocolDetailedTask &other) const;

    /*!
     * Read task from \a obj. Return an invalid task when "taskId" or "status" is missing.
     */
    [[nodiscard]] static McpProtocolDetailedTask fromJson(const QJsonObject &obj);
    /*!
     * Task fields, without "resultType".
     */
    [[nodiscard]] static QJsonObject toJson(const McpProtocolDetailedTask &task);

    /*!
     * Return true when task has an id and a known status.
     */
    [[nodiscard]] bool isValid() const;
    /*!
     * Return true when status is completed, failed or cancelled: task doesn't change anymore.
     */
    [[nodiscard]] bool isTerminal() const;

    /*!
     */
    [[nodiscard]] QString taskId() const;
    /*!
     */
    void setTaskId(const QString &newTaskId);

    /*!
     */
    [[nodiscard]] McpProtocolUtils::TaskStatus status() const;
    /*!
     */
    void setStatus(McpProtocolUtils::TaskStatus newStatus);

    /*!
     */
    [[nodiscard]] std::optional<QString> statusMessage() const;
    /*!
     */
    void setStatusMessage(const std::optional<QString> &newStatusMessage);

    /*!
     * ISO 8601 date.
     */
    [[nodiscard]] QString createdAt() const;
    /*!
     */
    void setCreatedAt(const QString &newCreatedAt);

    /*!
     * ISO 8601 date.
     */
    [[nodiscard]] QString lastUpdatedAt() const;
    /*!
     */
    void setLastUpdatedAt(const QString &newLastUpdatedAt);

    /*!
     * Lifetime of task in milliseconds, from its creation. Empty when unlimited.
     */
    [[nodiscard]] std::optional<qint64> ttlMs() const;
    /*!
     */
    void setTtlMs(std::optional<qint64> newTtlMs);

    /*!
     * Interval suggested by server between two "tasks/get" requests, in milliseconds.
     */
    [[nodiscard]] std::optional<qint64> pollIntervalMs() const;
    /*!
     */
    void setPollIntervalMs(std::optional<qint64> newPollIntervalMs);

    /*!
     * Status completed: result of the request (e.g. a CallToolResult).
     */
    [[nodiscard]] std::optional<QJsonObject> result() const;
    /*!
     */
    void setResult(const std::optional<QJsonObject> &newResult);

    /*!
     * Status failed: JSON-RPC error of the request.
     */
    [[nodiscard]] std::optional<McpProtocolError> error() const;
    /*!
     */
    void setError(const std::optional<McpProtocolError> &newError);

    /*!
     * Status input_required: requests to answer with "tasks/update", by key.
     * Each value is a server request without id ("method" and "params").
     */
    [[nodiscard]] std::optional<QJsonObject> inputRequests() const;
    /*!
     */
    void setInputRequests(const std::optional<QJsonObject> &newInputRequests);

private:
    QString mTaskId;
    McpProtocolUtils::TaskStatus mStatus = McpProtocolUtils::TaskStatus::Unknown;
    std::optional<QString> mStatusMessage;
    QString mCreatedAt;
    QString mLastUpdatedAt;
    std::optional<qint64> mTtlMs;
    std::optional<qint64> mPollIntervalMs;
    std::optional<QJsonObject> mResult;
    std::optional<McpProtocolError> mError;
    std::optional<QJsonObject> mInputRequests;
};
}
Q_DECLARE_TYPEINFO(TextAutoGenerateTextMcpProtocolCore::McpProtocolDetailedTask, Q_RELOCATABLE_TYPE);
TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolDetailedTask &t);
