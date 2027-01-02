/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once
#include "textautogeneratetextmcpprotocolcore_export.h"
#include <QByteArray>
#include <QString>
#include <cstdint>
#include <optional>
class QDebug;
class QJsonObject;
namespace TextAutoGenerateTextMcpProtocolCore
{
/*!
 * \class TextAutoGenerateTextMcpProtocolCore::McpProtocolStringSchema
 * \inmodule TextAutoGenerateTextMcpProtocolCore
 * \inheaderfile TextAutoGenerateTextMcpProtocolCore/McpProtocolStringSchema
 */
class TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT McpProtocolStringSchema
{
public:
    /*!
     */
    enum class Format : uint8_t {
        Date,
        DateTime,
        Email,
        Uri,
        Unknown,
    };

    /*!
     */
    McpProtocolStringSchema();

    /*!
     */
    [[nodiscard]] static QByteArray type();

    /*!
     */
    [[nodiscard]] bool operator==(const McpProtocolStringSchema &other) const;

    /*!
     */
    [[nodiscard]] static McpProtocolStringSchema fromJson(const QJsonObject &obj);
    /*!
     */
    [[nodiscard]] static QJsonObject toJson(const McpProtocolStringSchema &schema);

    /*!
     */
    [[nodiscard]] std::optional<QString> description() const;
    /*!
     */
    void setDescription(std::optional<QString> newDescription);

    /*!
     */
    [[nodiscard]] std::optional<QString> title() const;
    /*!
     */
    void setTitle(std::optional<QString> newTitle);

    /*!
     */
    [[nodiscard]] std::optional<QString> defaultValue() const;
    /*!
     */
    void setDefaultValue(std::optional<QString> newDefaultValue);

    /*!
     */
    [[nodiscard]] std::optional<int> minLength() const;
    /*!
     */
    void setMinLength(std::optional<int> newMinLength);

    /*!
     */
    [[nodiscard]] std::optional<int> maxLength() const;
    /*!
     */
    void setMaxLength(std::optional<int> newMaxLength);

    /*!
     */
    [[nodiscard]] std::optional<Format> format() const;
    /*!
     */
    void setFormat(std::optional<Format> newFormat);

    /*!
     */
    [[nodiscard]] static QString convertModeToString(McpProtocolStringSchema::Format format);
    /*!
     */
    [[nodiscard]] static McpProtocolStringSchema::Format convertModeFromString(const QString &str);

private:
    std::optional<Format> mFormat;
    std::optional<int> mMaxLength;
    std::optional<int> mMinLength;
    std::optional<QString> mDefaultValue;
    std::optional<QString> mDescription;
    std::optional<QString> mTitle;
};
}
Q_DECLARE_TYPEINFO(TextAutoGenerateTextMcpProtocolCore::McpProtocolStringSchema, Q_RELOCATABLE_TYPE);
TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolStringSchema &t);
