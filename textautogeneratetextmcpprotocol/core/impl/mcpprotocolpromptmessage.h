/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once
#include "mcpprotocolaudiocontent.h"
#include "mcpprotocolembeddedresource.h"
#include "mcpprotocolimagecontent.h"
#include "mcpprotocolresourcelink.h"
#include "mcpprotocoltextcontent.h"
#include "textautogeneratetextmcpprotocolcore_export.h"
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolUtils>
class QJsonObject;
class QDebug;
namespace TextAutoGenerateTextMcpProtocolCore
{
/*!
 * \class TextAutoGenerateTextMcpProtocolCore::McpProtocolPromptMessage
 * \inmodule TextAutoGenerateTextMcpProtocolCore
 * \inheaderfile TextAutoGenerateTextMcpProtocolCore/McpProtocolPromptMessage
 */
class TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT McpProtocolPromptMessage
{
public:
    /*!
     */
    McpProtocolPromptMessage();
    /*!
     */
    ~McpProtocolPromptMessage();
    /*!
     */
    McpProtocolPromptMessage(const McpProtocolPromptMessage &) = default;
    /*!
     */
    McpProtocolPromptMessage(McpProtocolPromptMessage &&) noexcept = default;
    /*!
     */
    McpProtocolPromptMessage &operator=(const McpProtocolPromptMessage &) = default;
    /*!
     */
    McpProtocolPromptMessage &operator=(McpProtocolPromptMessage &&) noexcept = default;

    /*!
     */
    [[nodiscard]] bool operator==(const McpProtocolPromptMessage &other) const;

    /*!
     */
    [[nodiscard]] static McpProtocolPromptMessage fromJson(const QJsonObject &obj);
    /*!
     */
    [[nodiscard]] static QJsonObject toJson(const McpProtocolPromptMessage &message);

    /*!
     */
    [[nodiscard]] bool isValid() const;

    /*!
     */
    [[nodiscard]] McpProtocolUtils::ContentBlock content() const;
    /*!
     */
    void setContent(McpProtocolUtils::ContentBlock newContent);

    /*!
     */
    [[nodiscard]] McpProtocolUtils::Role role() const;
    /*!
     */
    void setRole(McpProtocolUtils::Role newRole);

private:
    McpProtocolUtils::ContentBlock mContent;
    McpProtocolUtils::Role mRole = McpProtocolUtils::Role::Unknown;
};
}
Q_DECLARE_TYPEINFO(TextAutoGenerateTextMcpProtocolCore::McpProtocolPromptMessage, Q_RELOCATABLE_TYPE);
TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolPromptMessage &t);
