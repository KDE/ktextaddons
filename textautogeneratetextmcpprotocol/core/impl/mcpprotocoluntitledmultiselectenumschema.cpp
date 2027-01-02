/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "mcpprotocoluntitledmultiselectenumschema.h"
#include "textautogeneratetextmcpprotocol_core_debug.h"
#include <QDebug>
#include <QJsonArray>
#include <QJsonObject>
using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;
McpProtocolUntitledMultiSelectEnumSchema::McpProtocolUntitledMultiSelectEnumSchema() = default;

bool McpProtocolUntitledMultiSelectEnumSchema::operator==(const McpProtocolUntitledMultiSelectEnumSchema &other) const = default;
QStringList McpProtocolUntitledMultiSelectEnumSchema::Items::enumValue() const
{
    return mEnum;
}

void McpProtocolUntitledMultiSelectEnumSchema::Items::setEnum(QStringList newEnum)
{
    mEnum = std::move(newEnum);
}

bool McpProtocolUntitledMultiSelectEnumSchema::Items::operator==(const McpProtocolUntitledMultiSelectEnumSchema::Items &other) const = default;

QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolUntitledMultiSelectEnumSchema::Items &t)
{
    d.space() << "enumValue:" << t.enumValue();
    return d;
}

QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolUntitledMultiSelectEnumSchema &t)
{
    d.space() << "default:" << t.defaultValue();
    d.space() << "description:" << t.description();
    d.space() << "minItems:" << t.minItems();
    d.space() << "maxItems:" << t.maxItems();
    d.space() << "title:" << t.title();
    d.space() << "items:" << t.items();
    return d;
}

McpProtocolUntitledMultiSelectEnumSchema::Items McpProtocolUntitledMultiSelectEnumSchema::Items::fromJson(const QJsonObject &obj)
{
    if (!obj.value("enum"_L1).isArray()) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolUntitledMultiSelectEnumSchema::Items: missing required field 'enum'";
        return {};
    }
    if (!obj.contains("type"_L1)) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Missing required field: type";
        return {};
    }
    McpProtocolUntitledMultiSelectEnumSchema::Items result;
    if (obj.value("type"_L1).toString() != u"string"_s) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Field 'type' must be 'string', got: " << obj.value("type"_L1).toString();
        return {};
    }
    if (const QJsonValue enumValue2 = obj.value("enum"_L1); enumValue2.isArray()) {
        const QJsonArray arr = enumValue2.toArray();
        QStringList lst;
        lst.reserve(arr.count());
        for (const QJsonValue &v : arr) {
            lst.append(v.toString());
        }
        result.setEnum(std::move(lst));
    }
    return result;
}

QJsonObject McpProtocolUntitledMultiSelectEnumSchema::Items::toJson(const McpProtocolUntitledMultiSelectEnumSchema::Items &items)
{
    QJsonObject obj;
    obj["type"_L1] = u"string"_s;
    obj["enum"_L1] = QJsonArray::fromStringList(items.enumValue());
    return obj;
}

QByteArray McpProtocolUntitledMultiSelectEnumSchema::type()
{
    return "array"_ba;
}

McpProtocolUntitledMultiSelectEnumSchema McpProtocolUntitledMultiSelectEnumSchema::fromJson(const QJsonObject &obj)
{
    McpProtocolUntitledMultiSelectEnumSchema prompt;
    if (obj.value("type"_L1).toString() != QString::fromLatin1(McpProtocolUntitledMultiSelectEnumSchema::type())) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolUntitledMultiSelectEnumSchema: type is not correct " << obj.value("type"_L1).toString();
        return {};
    }
    // items is required: {"type": "string", "enum": [...]}
    if (const QJsonValue itemsValue = obj.value("items"_L1);
        !itemsValue.isObject() || itemsValue.toObject().value("type"_L1).toString() != "string"_L1 || !itemsValue.toObject().value("enum"_L1).isArray()) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "McpProtocolUntitledMultiSelectEnumSchema: missing required field 'items'";
        return {};
    }
    if (const QJsonValue defaultValue2 = obj.value("default"_L1); defaultValue2.isArray()) {
        const QJsonArray arr = defaultValue2.toArray();
        QStringList list_default;
        list_default.reserve(arr.count());
        for (const QJsonValue &v : arr) {
            list_default.append(v.toString());
        }
        prompt.setDefault(std::move(list_default));
    }
    if (obj.contains("description"_L1)) {
        prompt.setDescription(obj.value("description"_L1).toString());
    }
    if (const QJsonValue itemsValue = obj.value("items"_L1); itemsValue.isObject()) {
        prompt.setItems(McpProtocolUntitledMultiSelectEnumSchema::Items::fromJson(itemsValue.toObject()));
    }
    if (const QJsonValue maxItemsValue = obj.value("maxItems"_L1); maxItemsValue.isDouble()) {
        prompt.setMaxItems(maxItemsValue.toInt());
    }
    if (const QJsonValue minItemsValue = obj.value("minItems"_L1); minItemsValue.isDouble()) {
        prompt.setMinItems(minItemsValue.toInt());
    }
    if (obj.contains("title"_L1)) {
        prompt.setTitle(obj.value("title"_L1).toString());
    }
    return prompt;
}

QJsonObject McpProtocolUntitledMultiSelectEnumSchema::toJson(const McpProtocolUntitledMultiSelectEnumSchema &schema)
{
    QJsonObject obj;
    obj["type"_L1] = QString::fromLatin1(McpProtocolUntitledMultiSelectEnumSchema::type());
    obj["items"_L1] = McpProtocolUntitledMultiSelectEnumSchema::Items::toJson(schema.items());
    if (schema.defaultValue().has_value()) {
        obj.insert("default"_L1, QJsonArray::fromStringList(*schema.defaultValue()));
    }
    if (schema.description().has_value()) {
        obj.insert("description"_L1, *schema.description());
    }
    if (schema.maxItems().has_value()) {
        obj.insert("maxItems"_L1, *schema.maxItems());
    }
    if (schema.minItems().has_value()) {
        obj.insert("minItems"_L1, *schema.minItems());
    }
    if (schema.title().has_value()) {
        obj.insert("title"_L1, *schema.title());
    }
    return obj;
}

std::optional<QStringList> McpProtocolUntitledMultiSelectEnumSchema::defaultValue() const
{
    return mDefault;
}

void McpProtocolUntitledMultiSelectEnumSchema::setDefault(std::optional<QStringList> newDefault)
{
    mDefault = std::move(newDefault);
}

std::optional<QString> McpProtocolUntitledMultiSelectEnumSchema::description() const
{
    return mDescription;
}

void McpProtocolUntitledMultiSelectEnumSchema::setDescription(std::optional<QString> newDescription)
{
    mDescription = std::move(newDescription);
}

McpProtocolUntitledMultiSelectEnumSchema::Items McpProtocolUntitledMultiSelectEnumSchema::items() const
{
    return mItems;
}

void McpProtocolUntitledMultiSelectEnumSchema::setItems(const Items &newItems)
{
    mItems = newItems;
}

std::optional<int> McpProtocolUntitledMultiSelectEnumSchema::maxItems() const
{
    return mMaxItems;
}

void McpProtocolUntitledMultiSelectEnumSchema::setMaxItems(std::optional<int> newMaxItems)
{
    mMaxItems = newMaxItems;
}

std::optional<int> McpProtocolUntitledMultiSelectEnumSchema::minItems() const
{
    return mMinItems;
}

void McpProtocolUntitledMultiSelectEnumSchema::setMinItems(std::optional<int> newMinItems)
{
    mMinItems = newMinItems;
}

std::optional<QString> McpProtocolUntitledMultiSelectEnumSchema::title() const
{
    return mTitle;
}

void McpProtocolUntitledMultiSelectEnumSchema::setTitle(std::optional<QString> newTitle)
{
    mTitle = std::move(newTitle);
}
