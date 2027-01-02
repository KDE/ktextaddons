/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "mcpprotocoltoolexecution.h"
#include "textautogeneratetextmcpprotocol_core_debug.h"
#include <QDebug>
#include <QJsonObject>

using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;
McpProtocolToolExecution::McpProtocolToolExecution() = default;

McpProtocolToolExecution::~McpProtocolToolExecution() = default;

bool McpProtocolToolExecution::operator==(const McpProtocolToolExecution &other) const = default;

QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolToolExecution &t)
{
    d.space() << "taskSupport:" << t.taskSupport();
    return d;
}

McpProtocolToolExecution McpProtocolToolExecution::fromJson(const QJsonObject &obj)
{
    McpProtocolToolExecution result;
    if (const QJsonValue taskSupportValue = obj.value("taskSupport"_L1); taskSupportValue.isString()) {
        // Optional enum: ignore unknown values
        if (const TaskSupport support = McpProtocolToolExecution::convertTaskSupportFromString(taskSupportValue.toString()); support != TaskSupport::Unknown) {
            result.setTaskSupport(support);
        }
    }
    return result;
}

QJsonObject McpProtocolToolExecution::toJson(const McpProtocolToolExecution &execution)
{
    QJsonObject obj;
    if (execution.taskSupport().has_value() && *execution.taskSupport() != TaskSupport::Unknown) {
        obj["taskSupport"_L1] = convertTaskSupportToString(*execution.taskSupport());
    }
    return obj;
}

McpProtocolToolExecution::TaskSupport McpProtocolToolExecution::convertTaskSupportFromString(const QString &str)
{
    if (str == "forbidden"_L1) {
        return TaskSupport::Forbidden;
    }
    if (str == "optional"_L1) {
        return TaskSupport::Optional;
    }
    if (str == "required"_L1) {
        return TaskSupport::Required;
    }
    qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Invalid task support " << str;
    return TaskSupport::Unknown;
}

QString McpProtocolToolExecution::convertTaskSupportToString(McpProtocolToolExecution::TaskSupport mode)
{
    switch (mode) {
    case TaskSupport::Forbidden:
        return u"forbidden"_s;
    case TaskSupport::Optional:
        return u"optional"_s;
    case TaskSupport::Required:
        return u"required"_s;
    case TaskSupport::Unknown:
        return {};
    }
    return {};
}

std::optional<McpProtocolToolExecution::TaskSupport> McpProtocolToolExecution::taskSupport() const
{
    return mTaskSupport;
}

void McpProtocolToolExecution::setTaskSupport(std::optional<TaskSupport> newTaskSupport)
{
    mTaskSupport = newTaskSupport;
}

#include "moc_mcpprotocoltoolexecution.cpp"
