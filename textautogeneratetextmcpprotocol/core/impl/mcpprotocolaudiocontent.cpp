/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "mcpprotocolaudiocontent.h"
#include "textautogeneratetextmcpprotocol_core_debug.h"
#include <QJsonObject>
#include <utility>

using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;
McpProtocolAudioContent::McpProtocolAudioContent() = default;

QByteArray McpProtocolAudioContent::type()
{
    return "audio"_ba;
}

bool McpProtocolAudioContent::operator==(const McpProtocolAudioContent &other) const = default;

QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolAudioContent &t)
{
    d.space() << "annotations:" << t.annotations();
    d.space() << "meta:" << t.meta();
    d.space() << "mimetype:" << t.mimeType();
    d.space() << "data:" << t.data();
    return d;
}

std::optional<McpProtocolAnnotations> McpProtocolAudioContent::annotations() const
{
    return mAnnotations;
}

void McpProtocolAudioContent::setAnnotations(std::optional<McpProtocolAnnotations> newAnnotations)
{
    mAnnotations = std::move(newAnnotations);
}

McpProtocolAudioContent McpProtocolAudioContent::fromJson(const QJsonObject &obj)
{
    McpProtocolAudioContent audio;
    if (obj.value("type"_L1).toString() != QString::fromLatin1(McpProtocolAudioContent::type())) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG)
            << "McpProtocolAudioContent: field 'type' must be" << McpProtocolAudioContent::type() << "got:" << obj.value("type"_L1).toString();
        return {};
    }

    if (obj.contains("annotations"_L1)) {
        audio.setAnnotations(McpProtocolAnnotations::fromJson(obj["annotations"_L1].toObject()));
    }
    if (obj.contains("_meta"_L1)) {
        audio.setMeta(McpProtocolMeta::fromJson(obj["_meta"_L1].toObject()));
    }
    const QJsonValue dataValue = obj.value("data"_L1);
    if (!dataValue.isString()) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolAudioContent: missing required field 'data'";
        return {};
    }
    const QJsonValue mimeTypeValue = obj.value("mimeType"_L1);
    if (!mimeTypeValue.isString()) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolAudioContent: missing required field 'mimeType'";
        return {};
    }
    audio.setData(dataValue.toString());
    audio.setMimeType(mimeTypeValue.toString());
    return audio;
}

bool McpProtocolAudioContent::isValid() const
{
    return !mData.isEmpty() && !mMimeType.isEmpty();
}

std::optional<McpProtocolMeta> McpProtocolAudioContent::meta() const
{
    return mMeta;
}

void McpProtocolAudioContent::setMeta(std::optional<McpProtocolMeta> newMeta)
{
    mMeta = std::move(newMeta);
}

QJsonObject McpProtocolAudioContent::toJson(const McpProtocolAudioContent &audio)
{
    QJsonObject obj;
    obj["data"_L1] = audio.data();
    obj["mimeType"_L1] = audio.mimeType();
    obj["type"_L1] = QString::fromLatin1(audio.type());
    if (audio.annotations().has_value()) {
        obj["annotations"_L1] = McpProtocolAnnotations::toJson(*audio.annotations());
    }
    if (audio.meta().has_value()) {
        obj["_meta"_L1] = McpProtocolMeta::toJson(*audio.meta());
    }
    return obj;
}

QString McpProtocolAudioContent::data() const
{
    return mData;
}

void McpProtocolAudioContent::setData(const QString &newData)
{
    mData = newData;
}

QString McpProtocolAudioContent::mimeType() const
{
    return mMimeType;
}

void McpProtocolAudioContent::setMimeType(const QString &newMimeType)
{
    mMimeType = newMimeType;
}
