/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "mcpprotocoldetailedtask.h"
#include "textautogeneratetextmcpprotocol_core_debug.h"
#include <QDebug>

using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;

McpProtocolDetailedTask::McpProtocolDetailedTask() = default;

bool McpProtocolDetailedTask::operator==(const McpProtocolDetailedTask &other) const = default;

QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolDetailedTask &t)
{
    d.space() << "taskId:" << t.taskId();
    d.space() << "status:" << McpProtocolUtils::convertTaskStatusToString(t.status());
    d.space() << "statusMessage:" << t.statusMessage();
    d.space() << "createdAt:" << t.createdAt();
    d.space() << "lastUpdatedAt:" << t.lastUpdatedAt();
    d.space() << "ttlMs:" << t.ttlMs();
    d.space() << "pollIntervalMs:" << t.pollIntervalMs();
    d.space() << "result:" << t.result();
    d.space() << "error:" << t.error();
    d.space() << "inputRequests:" << t.inputRequests();
    return d;
}

McpProtocolDetailedTask McpProtocolDetailedTask::fromJson(const QJsonObject &obj)
{
    McpProtocolDetailedTask task;
    if (const QJsonValue taskIdValue = obj.value("taskId"_L1); taskIdValue.isString() && !taskIdValue.toString().isEmpty()) {
        task.setTaskId(taskIdValue.toString());
    } else {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolDetailedTask: missing required field 'taskId'";
        return {};
    }
    if (const QJsonValue statusValue = obj.value("status"_L1); statusValue.isString()) {
        task.setStatus(McpProtocolUtils::convertTaskStatusFromString(statusValue.toString()));
    }
    if (task.status() == McpProtocolUtils::TaskStatus::Unknown) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolDetailedTask: missing or invalid field 'status'";
        return {};
    }
    if (const QJsonValue statusMessageValue = obj.value("statusMessage"_L1); statusMessageValue.isString()) {
        task.setStatusMessage(statusMessageValue.toString());
    }
    task.setCreatedAt(obj.value("createdAt"_L1).toString());
    task.setLastUpdatedAt(obj.value("lastUpdatedAt"_L1).toString());
    // null means unlimited
    if (const QJsonValue ttlValue = obj.value("ttlMs"_L1); ttlValue.isDouble()) {
        task.setTtlMs(ttlValue.toInteger());
    }
    if (const QJsonValue pollIntervalValue = obj.value("pollIntervalMs"_L1); pollIntervalValue.isDouble()) {
        task.setPollIntervalMs(pollIntervalValue.toInteger());
    }
    if (const QJsonValue resultValue = obj.value("result"_L1); resultValue.isObject()) {
        task.setResult(resultValue.toObject());
    }
    if (const QJsonValue errorValue = obj.value("error"_L1); errorValue.isObject()) {
        task.setError(McpProtocolError::fromJson(errorValue.toObject()));
    }
    if (const QJsonValue inputRequestsValue = obj.value("inputRequests"_L1); inputRequestsValue.isObject()) {
        task.setInputRequests(inputRequestsValue.toObject());
    }
    return task;
}

QJsonObject McpProtocolDetailedTask::toJson(const McpProtocolDetailedTask &task)
{
    QJsonObject obj;
    obj["taskId"_L1] = task.taskId();
    obj["status"_L1] = McpProtocolUtils::convertTaskStatusToString(task.status());
    if (task.statusMessage().has_value()) {
        obj["statusMessage"_L1] = *task.statusMessage();
    }
    obj["createdAt"_L1] = task.createdAt();
    obj["lastUpdatedAt"_L1] = task.lastUpdatedAt();
    obj["ttlMs"_L1] = task.ttlMs().has_value() ? QJsonValue(*task.ttlMs()) : QJsonValue(QJsonValue::Null);
    if (task.pollIntervalMs().has_value()) {
        obj["pollIntervalMs"_L1] = *task.pollIntervalMs();
    }
    if (task.result().has_value()) {
        obj["result"_L1] = *task.result();
    }
    if (task.error().has_value()) {
        obj["error"_L1] = McpProtocolError::toJson(*task.error());
    }
    if (task.inputRequests().has_value()) {
        obj["inputRequests"_L1] = *task.inputRequests();
    }
    return obj;
}

bool McpProtocolDetailedTask::isValid() const
{
    return !mTaskId.isEmpty() && mStatus != McpProtocolUtils::TaskStatus::Unknown;
}

bool McpProtocolDetailedTask::isTerminal() const
{
    return mStatus == McpProtocolUtils::TaskStatus::Completed || mStatus == McpProtocolUtils::TaskStatus::Failed
        || mStatus == McpProtocolUtils::TaskStatus::Cancelled;
}

QString McpProtocolDetailedTask::taskId() const
{
    return mTaskId;
}

void McpProtocolDetailedTask::setTaskId(const QString &newTaskId)
{
    mTaskId = newTaskId;
}

McpProtocolUtils::TaskStatus McpProtocolDetailedTask::status() const
{
    return mStatus;
}

void McpProtocolDetailedTask::setStatus(McpProtocolUtils::TaskStatus newStatus)
{
    mStatus = newStatus;
}

std::optional<QString> McpProtocolDetailedTask::statusMessage() const
{
    return mStatusMessage;
}

void McpProtocolDetailedTask::setStatusMessage(const std::optional<QString> &newStatusMessage)
{
    mStatusMessage = newStatusMessage;
}

QString McpProtocolDetailedTask::createdAt() const
{
    return mCreatedAt;
}

void McpProtocolDetailedTask::setCreatedAt(const QString &newCreatedAt)
{
    mCreatedAt = newCreatedAt;
}

QString McpProtocolDetailedTask::lastUpdatedAt() const
{
    return mLastUpdatedAt;
}

void McpProtocolDetailedTask::setLastUpdatedAt(const QString &newLastUpdatedAt)
{
    mLastUpdatedAt = newLastUpdatedAt;
}

std::optional<qint64> McpProtocolDetailedTask::ttlMs() const
{
    return mTtlMs;
}

void McpProtocolDetailedTask::setTtlMs(std::optional<qint64> newTtlMs)
{
    mTtlMs = newTtlMs;
}

std::optional<qint64> McpProtocolDetailedTask::pollIntervalMs() const
{
    return mPollIntervalMs;
}

void McpProtocolDetailedTask::setPollIntervalMs(std::optional<qint64> newPollIntervalMs)
{
    mPollIntervalMs = newPollIntervalMs;
}

std::optional<QJsonObject> McpProtocolDetailedTask::result() const
{
    return mResult;
}

void McpProtocolDetailedTask::setResult(const std::optional<QJsonObject> &newResult)
{
    mResult = newResult;
}

std::optional<McpProtocolError> McpProtocolDetailedTask::error() const
{
    return mError;
}

void McpProtocolDetailedTask::setError(const std::optional<McpProtocolError> &newError)
{
    mError = newError;
}

std::optional<QJsonObject> McpProtocolDetailedTask::inputRequests() const
{
    return mInputRequests;
}

void McpProtocolDetailedTask::setInputRequests(const std::optional<QJsonObject> &newInputRequests)
{
    mInputRequests = newInputRequests;
}
