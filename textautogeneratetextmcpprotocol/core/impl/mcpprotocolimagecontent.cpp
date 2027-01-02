/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "mcpprotocolimagecontent.h"
#include "textautogeneratetextmcpprotocol_core_debug.h"
#include <QDebug>
#include <QJsonObject>
#include <utility>
using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;
McpProtocolImageContent::McpProtocolImageContent() = default;

QByteArray McpProtocolImageContent::type()
{
    return "image"_ba;
}

QString McpProtocolImageContent::mimeType() const
{
    return mMimeType;
}

void McpProtocolImageContent::setMimeType(const QString &newMimeType)
{
    mMimeType = newMimeType;
}

QString McpProtocolImageContent::data() const
{
    return mData;
}

void McpProtocolImageContent::setData(const QString &newData)
{
    mData = newData;
}

bool McpProtocolImageContent::operator==(const McpProtocolImageContent &other) const = default;

std::optional<McpProtocolAnnotations> McpProtocolImageContent::annotations() const
{
    return mAnnotations;
}

void McpProtocolImageContent::setAnnotations(std::optional<McpProtocolAnnotations> newAnnotations)
{
    mAnnotations = std::move(newAnnotations);
}

std::optional<McpProtocolMeta> McpProtocolImageContent::meta() const
{
    return mMeta;
}

void McpProtocolImageContent::setMeta(std::optional<McpProtocolMeta> newMeta)
{
    mMeta = std::move(newMeta);
}

bool McpProtocolImageContent::isValid() const
{
    return !mData.isEmpty() && !mMimeType.isEmpty();
}

McpProtocolImageContent McpProtocolImageContent::fromJson(const QJsonObject &obj)
{
    McpProtocolImageContent image;
    if (obj.value("type"_L1).toString() != QString::fromLatin1(McpProtocolImageContent::type())) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG)
            << "McpProtocolImageContent: field 'type' must be" << McpProtocolImageContent::type() << "got:" << obj.value("type"_L1).toString();
        return {};
    }
    if (const QJsonValue metaValue = obj.value("_meta"_L1); metaValue.isObject()) {
        image.setMeta(McpProtocolMeta::fromJson(metaValue.toObject()));
    }
    if (const QJsonValue annotationsValue = obj.value("annotations"_L1); annotationsValue.isObject()) {
        image.setAnnotations(McpProtocolAnnotations::fromJson(annotationsValue.toObject()));
    }

    if (const QJsonValue dataValue = obj.value("data"_L1); dataValue.isString()) {
        image.setData(dataValue.toString());
    } else {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolImageContent: missing required field 'data'";
        return {};
    }
    if (const QJsonValue mimeTypeValue = obj.value("mimeType"_L1); mimeTypeValue.isString()) {
        image.setMimeType(mimeTypeValue.toString());
    } else {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolImageContent: missing required field 'mimeType'";
        return {};
    }
    return image;
}

QJsonObject McpProtocolImageContent::toJson(const McpProtocolImageContent &image)
{
    QJsonObject obj;
    obj["type"_L1] = QString::fromLatin1(image.type());
    obj["data"_L1] = image.data();
    obj["mimeType"_L1] = image.mimeType();
    if (image.annotations().has_value()) {
        obj["annotations"_L1] = McpProtocolAnnotations::toJson(*image.annotations());
    }
    if (image.meta().has_value()) {
        obj["_meta"_L1] = McpProtocolMeta::toJson(*image.meta());
    }
    return obj;
}

QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolImageContent &t)
{
    d.space() << "data:" << t.data();
    d.space() << "mimeType:" << t.mimeType();
    d.space() << "annotations:" << t.annotations();
    d.space() << "meta:" << t.meta();
    return d;
}
