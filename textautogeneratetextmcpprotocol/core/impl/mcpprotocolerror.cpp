/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "mcpprotocolerror.h"
#include "textautogeneratetextmcpprotocol_core_debug.h"
#include <QJsonObject>

#include <QDebug>
#include <utility>
using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;
McpProtocolError::McpProtocolError() = default;

bool McpProtocolError::operator==(const McpProtocolError &other) const = default;

QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolError &t)
{
    d.space() << "code:" << t.code();
    d.space() << "data:" << t.data();
    d.space() << "message:" << t.message();
    return d;
}

bool McpProtocolError::isValid() const
{
    return !mMessage.isEmpty();
}

McpProtocolError McpProtocolError::fromJson(const QJsonObject &obj)
{
    const QJsonValue codeValue = obj.value("code"_L1);
    if (!codeValue.isDouble()) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolError: missing required field 'code'";
        return {};
    }
    const QJsonValue messageValue = obj.value("message"_L1);
    if (!messageValue.isString()) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolError: missing required field 'message'";
        return {};
    }
    McpProtocolError error;
    error.setCode(codeValue.toInt());
    if (obj.contains("data"_L1)) {
        error.setData(obj["data"_L1]);
    }
    error.setMessage(messageValue.toString());
    return error;
}

QJsonObject McpProtocolError::toJson(const McpProtocolError &error)
{
    QJsonObject obj;
    obj["code"_L1] = error.code();
    obj["message"_L1] = error.message();
    if (error.data().has_value()) {
        obj["data"_L1] = *error.data();
    }
    return obj;
}

int McpProtocolError::code() const
{
    return mCode;
}

void McpProtocolError::setCode(int newCode)
{
    mCode = newCode;
}

std::optional<QJsonValue> McpProtocolError::data() const
{
    return mData;
}

void McpProtocolError::setData(std::optional<QJsonValue> newData)
{
    mData = std::move(newData);
}

QString McpProtocolError::message() const
{
    return mMessage;
}

void McpProtocolError::setMessage(const QString &newMessage)
{
    mMessage = newMessage;
}
