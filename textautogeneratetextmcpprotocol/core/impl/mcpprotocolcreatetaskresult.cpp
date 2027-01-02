/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "mcpprotocolcreatetaskresult.h"
#include "textautogeneratetextmcpprotocol_core_debug.h"
#include <QDebug>
#include <QJsonObject>
#include <utility>

using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;
McpProtocolCreateTaskResult::McpProtocolCreateTaskResult() = default;

bool McpProtocolCreateTaskResult::operator==(const McpProtocolCreateTaskResult &other) const = default;

QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolCreateTaskResult &t)
{
    d.space() << "meta:" << t.meta();
    d.space() << "task:" << t.task();
    return d;
}

McpProtocolCreateTaskResult McpProtocolCreateTaskResult::fromJson(const QJsonObject &obj)
{
    const QJsonValue taskValue = obj.value("task"_L1);
    if (!taskValue.isObject()) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolCreateTaskResult: missing required field 'task'";
        return {};
    }
    McpProtocolTask task = McpProtocolTask::fromJson(taskValue.toObject());
    if (task == McpProtocolTask()) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolCreateTaskResult: invalid field 'task'";
        return {};
    }
    McpProtocolCreateTaskResult result;
    if (const QJsonValue metaValue = obj.value("_meta"_L1); metaValue.isObject()) {
        result.setMeta(McpProtocolMeta::fromJson(metaValue.toObject()));
    }
    result.setTask(std::move(task));
    return result;
}

QJsonObject McpProtocolCreateTaskResult::toJson(const McpProtocolCreateTaskResult &result)
{
    QJsonObject obj;
    obj["task"_L1] = McpProtocolTask::toJson(result.task());
    if (result.meta().has_value()) {
        obj["_meta"_L1] = McpProtocolMeta::toJson(*result.meta());
    }
    return obj;
}

std::optional<McpProtocolMeta> McpProtocolCreateTaskResult::meta() const
{
    return mMeta;
}

void McpProtocolCreateTaskResult::setMeta(std::optional<McpProtocolMeta> newMeta)
{
    mMeta = std::move(newMeta);
}

McpProtocolTask McpProtocolCreateTaskResult::task() const
{
    return mTask;
}

void McpProtocolCreateTaskResult::setTask(McpProtocolTask newTask)
{
    mTask = std::move(newTask);
}
