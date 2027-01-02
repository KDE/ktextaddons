/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once
#include "textautogeneratetextmcpprotocolcore_export.h"
#include <QList>
#include <QString>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolUtils>
#include <optional>
class QJsonObject;
class QDebug;
namespace TextAutoGenerateTextMcpProtocolCore
{
/*!
 * \class TextAutoGenerateTextMcpProtocolCore::McpProtocolAnnotations
 * \inmodule TextAutoGenerateTextMcpProtocolCore
 * \inheaderfile TextAutoGenerateTextMcpProtocolCore/McpProtocolAnnotations
 */
class TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT McpProtocolAnnotations
{
public:
    /*!
     */
    McpProtocolAnnotations();

    /*!
     */
    [[nodiscard]] bool operator==(const McpProtocolAnnotations &other) const;

    /*!
     */
    [[nodiscard]] static McpProtocolAnnotations fromJson(const QJsonObject &obj);
    /*!
     */
    [[nodiscard]] static QJsonObject toJson(const McpProtocolAnnotations &annot);

    /*!
     */
    [[nodiscard]] std::optional<double> priority() const;
    /*!
     */
    void setPriority(std::optional<double> newPriority);

    /*!
     */
    [[nodiscard]] std::optional<QString> lastModified() const;
    /*!
     */
    void setLastModified(std::optional<QString> newLastModified);

    /*!
     */
    [[nodiscard]] std::optional<QList<McpProtocolUtils::Role>> audience() const;
    /*!
     */
    void setAudience(std::optional<QList<McpProtocolUtils::Role>> newAudience);

private:
    std::optional<QString> mLastModified;
    std::optional<double> mPriority;
    std::optional<QList<McpProtocolUtils::Role>> mAudience;
};
}
Q_DECLARE_TYPEINFO(TextAutoGenerateTextMcpProtocolCore::McpProtocolAnnotations, Q_RELOCATABLE_TYPE);
TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolAnnotations &t);
