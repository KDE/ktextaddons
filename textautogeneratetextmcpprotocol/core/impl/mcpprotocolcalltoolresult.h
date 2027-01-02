/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once
#include "textautogeneratetextmcpprotocolcore_export.h"
#include <QJsonValue>
#include <QList>
#include <QMap>
#include <QString>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolAudioContent>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolEmbeddedResource>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolImageContent>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolMeta>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolResourceLink>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolTextContent>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolUtils>
#include <optional>

class QDebug;
class QJsonObject;
namespace TextAutoGenerateTextMcpProtocolCore
{
/*!
 * \class TextAutoGenerateTextMcpProtocolCore::McpProtocolCallToolResult
 * \inmodule TextAutoGenerateTextMcpProtocolCore
 * \inheaderfile TextAutoGenerateTextMcpProtocolCore/McpProtocolCallToolResult
 */
class TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT McpProtocolCallToolResult
{
public:
    /*!
     */
    McpProtocolCallToolResult();

    /*!
     */
    [[nodiscard]] bool operator==(const McpProtocolCallToolResult &other) const;

    /*!
     */
    [[nodiscard]] static McpProtocolCallToolResult fromJson(const QJsonObject &obj);
    /*!
     */
    [[nodiscard]] static QJsonObject toJson(const McpProtocolCallToolResult &result);

    /*!
     */
    [[nodiscard]] std::optional<McpProtocolMeta> meta() const;
    /*!
     */
    void setMeta(std::optional<McpProtocolMeta> newMeta);

    /*!
     */
    [[nodiscard]] QList<McpProtocolUtils::ContentBlock> content() const;
    /*!
     */
    void setContent(QList<McpProtocolUtils::ContentBlock> newContent);

    /*!
     */
    [[nodiscard]] std::optional<bool> isError() const;
    /*!
     */
    void setIsError(std::optional<bool> newIsError);
    /*!
     */
    [[nodiscard]] std::optional<QMap<QString, QJsonValue>> structuredContent() const;
    /*!
     */
    void setStructuredContent(std::optional<QMap<QString, QJsonValue>> newStructuredContent);

private:
    std::optional<McpProtocolMeta> mMeta;
    QList<McpProtocolUtils::ContentBlock> mContent;
    std::optional<bool> mIsError;
    std::optional<QMap<QString, QJsonValue>> mStructuredContent;
};
}
Q_DECLARE_TYPEINFO(TextAutoGenerateTextMcpProtocolCore::McpProtocolCallToolResult, Q_RELOCATABLE_TYPE);
TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolCallToolResult &t);
