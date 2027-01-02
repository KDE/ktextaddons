/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once
#include "textautogeneratetextmcpprotocolcore_export.h"
#include <QString>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolMeta>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolUtils>
#include <optional>
class QJsonObject;
class QDebug;
namespace TextAutoGenerateTextMcpProtocolCore
{
/*!
 * \class TextAutoGenerateTextMcpProtocolCore::McpProtocolCancelledNotificationParams
 * \inmodule TextAutoGenerateTextMcpProtocolCore
 * \inheaderfile TextAutoGenerateTextMcpProtocolCore/McpProtocolCancelledNotificationParams
 */
class TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT McpProtocolCancelledNotificationParams
{
public:
    /*!
     */
    McpProtocolCancelledNotificationParams();

    /*!
     */
    [[nodiscard]] bool operator==(const McpProtocolCancelledNotificationParams &other) const;

    /*!
     */
    [[nodiscard]] static McpProtocolCancelledNotificationParams fromJson(const QJsonObject &obj);
    /*!
     */
    [[nodiscard]] static QJsonObject toJson(const McpProtocolCancelledNotificationParams &params);

    /*!
     */
    [[nodiscard]] std::optional<McpProtocolMeta> meta() const;
    /*!
     */
    void setMeta(std::optional<McpProtocolMeta> newMeta);

    /*!
     */
    [[nodiscard]] std::optional<QString> reason() const;
    /*!
     */
    void setReason(std::optional<QString> newReason);

    /*!
     */
    [[nodiscard]] std::optional<McpProtocolUtils::RequestId> requestId() const;
    /*!
     */
    void setRequestId(std::optional<McpProtocolUtils::RequestId> newRequestId);

private:
    std::optional<McpProtocolMeta> mMeta;
    std::optional<QString> mReason;
    std::optional<McpProtocolUtils::RequestId> mRequestId;
};
}
Q_DECLARE_TYPEINFO(TextAutoGenerateTextMcpProtocolCore::McpProtocolCancelledNotificationParams, Q_RELOCATABLE_TYPE);
TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolCancelledNotificationParams &t);
