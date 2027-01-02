/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once
#include "textautogeneratetextmcpprotocolcore_export.h"
#include <QMap>
#include <QString>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolPromptReference>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolRequestMeta>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolResourceTemplateReference>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolUtils>
#include <optional>
class QJsonObject;
class QDebug;
namespace TextAutoGenerateTextMcpProtocolCore
{
/*!
 * \class TextAutoGenerateTextMcpProtocolCore::McpProtocolCompleteRequestParams
 * \inmodule TextAutoGenerateTextMcpProtocolCore
 * \inheaderfile TextAutoGenerateTextMcpProtocolCore/McpProtocolCompleteRequestParams
 */
class TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT McpProtocolCompleteRequestParams
{
public:
    using Meta = McpProtocolRequestMeta;

    /*!
     * \class TextAutoGenerateTextMcpProtocolCore::McpProtocolCompleteRequestParams::Argument
     * \inmodule TextAutoGenerateTextMcpProtocolCore
     * \inheaderfile TextAutoGenerateTextMcpProtocolCore/McpProtocolCompleteRequestParams
     */
    struct TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT Argument {
        /*!
         */
        QString mName;
        /*!
         */
        QString mValue;
        /*!
         */
        [[nodiscard]] static McpProtocolCompleteRequestParams::Argument fromJson(const QJsonObject &obj);
        /*!
         */
        [[nodiscard]] static QJsonObject toJson(const McpProtocolCompleteRequestParams::Argument &argument);
        /*!
         */
        [[nodiscard]] bool operator==(const McpProtocolCompleteRequestParams::Argument &other) const;
        /*!
         */
        [[nodiscard]] bool isValid() const;

        /*!
         */
        [[nodiscard]] QString value() const;
        /*!
         */
        void setValue(const QString &newValue);

        /*!
         */
        [[nodiscard]] QString name() const;
        /*!
         */
        void setName(const QString &newName);
    };

    /*!
     * \class TextAutoGenerateTextMcpProtocolCore::McpProtocolCompleteRequestParams::Context
     * \inmodule TextAutoGenerateTextMcpProtocolCore
     * \inheaderfile TextAutoGenerateTextMcpProtocolCore/McpProtocolCompleteRequestParams
     */
    struct TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT Context {
        /*!
         */
        std::optional<QMap<QString, QString>> mArguments;
        /*!
         */
        [[nodiscard]] static McpProtocolCompleteRequestParams::Context fromJson(const QJsonObject &obj);
        /*!
         */
        [[nodiscard]] static QJsonObject toJson(const McpProtocolCompleteRequestParams::Context &context);
        /*!
         */
        [[nodiscard]] bool operator==(const McpProtocolCompleteRequestParams::Context &other) const;

        /*!
         */
        [[nodiscard]] std::optional<QMap<QString, QString>> arguments() const;
        /*!
         */
        void setArguments(std::optional<QMap<QString, QString>> newArguments);
    };
    /*!
     */
    McpProtocolCompleteRequestParams();

    /*!
     */
    [[nodiscard]] bool operator==(const McpProtocolCompleteRequestParams &other) const;

    /*!
     */
    [[nodiscard]] bool isValid() const;

    /*!
     */
    [[nodiscard]] static McpProtocolCompleteRequestParams fromJson(const QJsonObject &obj);
    /*!
     */
    [[nodiscard]] static QJsonObject toJson(const McpProtocolCompleteRequestParams &params);

    /*!
     */
    [[nodiscard]] std::optional<Meta> meta() const;
    /*!
     */
    void setMeta(std::optional<Meta> newMeta);

    /*!
     */
    [[nodiscard]] Argument argument() const;
    /*!
     */
    void setArgument(Argument newArgument);

    /*!
     */
    [[nodiscard]] std::optional<Context> context() const;
    /*!
     */
    void setContext(std::optional<Context> newContext);

    /*!
     */
    [[nodiscard]] McpProtocolUtils::CompleteRequestParamsRef ref() const;
    /*!
     */
    void setRef(McpProtocolUtils::CompleteRequestParamsRef newRef);

private:
    Argument mArgument;
    std::optional<Context> mContext;
    McpProtocolUtils::CompleteRequestParamsRef mRef;
    std::optional<Meta> mMeta;
};
}
Q_DECLARE_TYPEINFO(TextAutoGenerateTextMcpProtocolCore::McpProtocolCompleteRequestParams, Q_RELOCATABLE_TYPE);
TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolCompleteRequestParams &t);
TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QDebug operator<<(QDebug d,
                                                             const TextAutoGenerateTextMcpProtocolCore::McpProtocolCompleteRequestParams::Argument &t);
TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolCompleteRequestParams::Context &t);
