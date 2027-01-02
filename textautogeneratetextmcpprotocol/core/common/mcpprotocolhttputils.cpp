/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "mcpprotocolhttputils.h"
#include "impl/mcpprotocolutils.h"
#include <QJsonObject>
#include <algorithm>

using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;

namespace
{
constexpr QByteArrayView base64Prefix{"=?base64?"};
constexpr QByteArrayView base64Suffix{"?="};

[[nodiscard]] bool isPrintableAscii(QByteArrayView value)
{
    return std::all_of(value.cbegin(), value.cend(), [](char c) {
        return c >= 0x20 && c <= 0x7e;
    });
}

[[nodiscard]] bool isBase64Encoded(QByteArrayView value)
{
    return value.size() >= base64Prefix.size() + base64Suffix.size() && value.startsWith(base64Prefix) && value.endsWith(base64Suffix);
}
}

QString McpProtocolHttpUtils::messageProtocolVersion(const QJsonObject &message)
{
    return message.value("params"_L1).toObject().value("_meta"_L1).toObject().value(McpProtocolUtils::metaProtocolVersionKey).toString();
}

bool McpProtocolHttpUtils::isStatelessProtocolVersion(const QString &version)
{
    return McpProtocolUtils::convertProtocolVersionFromString(version) >= McpProtocolUtils::ProtocolVersion::V2026_07_28;
}

bool McpProtocolHttpUtils::requiresNameHeader(const QString &method)
{
    return method == "tools/call"_L1 || method == "prompts/get"_L1 || method == "resources/read"_L1 || method == "tasks/get"_L1 || method == "tasks/update"_L1
        || method == "tasks/cancel"_L1;
}

QString McpProtocolHttpUtils::nameHeaderValue(const QJsonObject &message)
{
    const QString method = message.value("method"_L1).toString();
    if (!requiresNameHeader(method)) {
        return {};
    }
    const QJsonObject params = message.value("params"_L1).toObject();
    if (method == "resources/read"_L1) {
        return params.value("uri"_L1).toString();
    }
    // Tasks extension: requests are routed with task id
    if (method.startsWith("tasks/"_L1)) {
        return params.value("taskId"_L1).toString();
    }
    return params.value("name"_L1).toString();
}

QByteArray McpProtocolHttpUtils::encodeHeaderValue(const QString &value)
{
    const QByteArray utf8 = value.toUtf8();
    // HTTP removes leading and trailing whitespaces of header values
    const bool plain = isPrintableAscii(utf8) && !isBase64Encoded(utf8) && !utf8.startsWith(' ') && !utf8.endsWith(' ');
    if (plain) {
        return utf8;
    }
    return base64Prefix.toByteArray() + utf8.toBase64() + base64Suffix.toByteArray();
}

std::optional<QString> McpProtocolHttpUtils::decodeHeaderValue(const QByteArray &value)
{
    if (isBase64Encoded(value)) {
        const QByteArrayView encoded = QByteArrayView(value).sliced(base64Prefix.size(), value.size() - base64Prefix.size() - base64Suffix.size());
        const auto decoded = QByteArray::fromBase64Encoding(encoded.toByteArray(), QByteArray::AbortOnBase64DecodingErrors);
        if (!decoded) {
            return std::nullopt;
        }
        return QString::fromUtf8(*decoded);
    }
    if (!isPrintableAscii(value)) {
        return std::nullopt;
    }
    return QString::fromLatin1(value);
}
