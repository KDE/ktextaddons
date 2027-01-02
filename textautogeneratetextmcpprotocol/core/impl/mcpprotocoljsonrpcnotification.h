/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once
#include "textautogeneratetextmcpprotocolcore_export.h"
#include <QJsonValue>
#include <QMap>
#include <QString>
#include <optional>
class QJsonObject;
class QDebug;
namespace TextAutoGenerateTextMcpProtocolCore
{
/*!
 * \class TextAutoGenerateTextMcpProtocolCore::McpProtocolJSONRPCNotification
 * \inmodule TextAutoGenerateTextMcpProtocolCore
 * \inheaderfile TextAutoGenerateTextMcpProtocolCore/McpProtocolJSONRPCNotification
 */
class TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT McpProtocolJSONRPCNotification
{
public:
    /*!
     */
    McpProtocolJSONRPCNotification();

    /*!
     */
    [[nodiscard]] bool operator==(const McpProtocolJSONRPCNotification &other) const;

    /*!
     */
    [[nodiscard]] static McpProtocolJSONRPCNotification fromJson(const QJsonObject &obj);
    /*!
     */
    [[nodiscard]] static QJsonObject toJson(const McpProtocolJSONRPCNotification &notification);

    /*!
     */
    [[nodiscard]] QString method() const;
    /*!
     */
    void setMethod(const QString &newMethod);

    /*!
     */
    [[nodiscard]] std::optional<QMap<QString, QJsonValue>> params() const;
    /*!
     */
    void setParams(std::optional<QMap<QString, QJsonValue>> newParams);

private:
    QString mMethod;
    std::optional<QMap<QString, QJsonValue>> mParams;
};
}
Q_DECLARE_TYPEINFO(TextAutoGenerateTextMcpProtocolCore::McpProtocolJSONRPCNotification, Q_RELOCATABLE_TYPE);
TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolJSONRPCNotification &t);
