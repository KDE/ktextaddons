/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once
#include "textautogeneratetextmcpprotocolcore_export.h"

#include <QStringList>
#include <optional>
class QDebug;
class QJsonObject;
namespace TextAutoGenerateTextMcpProtocolCore
{
/*!
 * \class TextAutoGenerateTextMcpProtocolCore::McpProtocolIcon
 * \inmodule TextAutoGenerateTextMcpProtocolCore
 * \inheaderfile TextAutoGenerateTextMcpProtocolCore/McpProtocolIcon
 */
class TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT McpProtocolIcon
{
public:
    /*!
     */
    McpProtocolIcon();

    /*!
     */
    [[nodiscard]] bool operator==(const McpProtocolIcon &other) const;

    /*!
     */
    [[nodiscard]] bool isValid() const;

    /*!
     */
    [[nodiscard]] std::optional<QString> mimeType() const;
    /*!
     */
    void setMimeType(std::optional<QString> newMimeType);

    /*!
     */
    [[nodiscard]] std::optional<QStringList> sizes() const;
    /*!
     */
    void setSizes(std::optional<QStringList> newSizes);

    /*!
     */
    [[nodiscard]] std::optional<QString> theme() const;
    /*!
     */
    void setTheme(std::optional<QString> newTheme);

    /*!
     */
    [[nodiscard]] QString src() const;
    /*!
     */
    void setSrc(const QString &newSrc);

    /*!
     */
    [[nodiscard]] static McpProtocolIcon fromJson(const QJsonObject &obj);
    /*!
     */
    [[nodiscard]] static QJsonObject toJson(const McpProtocolIcon &icon);

private:
    QString mSrc;
    std::optional<QString> mMimeType;
    std::optional<QStringList> mSizes; // e.g. "48x48", "96x96", "any"
    std::optional<QString> mTheme; // "light" or "dark"
};
}
Q_DECLARE_TYPEINFO(TextAutoGenerateTextMcpProtocolCore::McpProtocolIcon, Q_RELOCATABLE_TYPE);
TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolIcon &t);
