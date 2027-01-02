/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once
#include "textautogeneratetextmcpprotocolcore_export.h"
#include <QByteArray>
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
 * \class TextAutoGenerateTextMcpProtocolCore::McpProtocolToolResultContent
 * \inmodule TextAutoGenerateTextMcpProtocolCore
 * \inheaderfile TextAutoGenerateTextMcpProtocolCore/McpProtocolToolResultContent
 */
class TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT McpProtocolToolResultContent
{
public:
    /*!
     */
    McpProtocolToolResultContent();

    /*!
     */
    [[nodiscard]] static QByteArray type();

    /*!
     */
    [[nodiscard]] bool operator==(const McpProtocolToolResultContent &other) const;

    /*!
     */
    [[nodiscard]] static McpProtocolToolResultContent fromJson(const QJsonObject &obj);
    /*!
     */
    [[nodiscard]] static QJsonObject toJson(const McpProtocolToolResultContent &tool);

    /*!
     */
    [[nodiscard]] bool isValid() const;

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

    /*!
     */
    [[nodiscard]] QString toolUseId() const;
    /*!
     */
    void setToolUseId(const QString &newToolUseId);

private:
    std::optional<McpProtocolMeta> mMeta;

    QList<McpProtocolUtils::ContentBlock> mContent;
    std::optional<bool> mIsError;
    std::optional<QMap<QString, QJsonValue>> mStructuredContent;
    QString mToolUseId;
};
}
Q_DECLARE_TYPEINFO(TextAutoGenerateTextMcpProtocolCore::McpProtocolToolResultContent, Q_RELOCATABLE_TYPE);
TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolToolResultContent &t);
