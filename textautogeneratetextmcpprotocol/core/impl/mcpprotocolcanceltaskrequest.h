/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once
#include "textautogeneratetextmcpprotocolcore_export.h"
#include <QByteArray>
#include <QString>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolUtils>
class QJsonObject;
class QDebug;
namespace TextAutoGenerateTextMcpProtocolCore
{
/*!
 * \class TextAutoGenerateTextMcpProtocolCore::McpProtocolCancelTaskRequest
 * \inmodule TextAutoGenerateTextMcpProtocolCore
 * \inheaderfile TextAutoGenerateTextMcpProtocolCore/McpProtocolCancelTaskRequest
 */
class TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT McpProtocolCancelTaskRequest
{
public:
    /*!
     * \class TextAutoGenerateTextMcpProtocolCore::McpProtocolCancelTaskRequest::Params
     * \inmodule TextAutoGenerateTextMcpProtocolCore
     * \inheaderfile TextAutoGenerateTextMcpProtocolCore/McpProtocolCancelTaskRequest
     */
    struct TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT Params {
        /*!
         */
        QString mTaskId;

        /*!
         */
        [[nodiscard]] QString taskId() const;
        /*!
         */
        void setTaskId(const QString &newTaskId);
        /*!
         */
        [[nodiscard]] bool operator==(const McpProtocolCancelTaskRequest::Params &other) const;
        /*!
         */
        [[nodiscard]] bool isValid() const;
        /*!
         */
        [[nodiscard]] static Params fromJson(const QJsonObject &obj);
        /*!
         */
        [[nodiscard]] static QJsonObject toJson(const Params &params);
    };
    /*!
     */
    McpProtocolCancelTaskRequest();

    /*!
     */
    [[nodiscard]] static QByteArray type();

    /*!
     */
    [[nodiscard]] bool operator==(const McpProtocolCancelTaskRequest &other) const;

    /*!
     */
    [[nodiscard]] static McpProtocolCancelTaskRequest fromJson(const QJsonObject &obj);
    /*!
     */
    [[nodiscard]] static QJsonObject toJson(const McpProtocolCancelTaskRequest &request);

    /*!
     */
    [[nodiscard]] McpProtocolCancelTaskRequest::Params params() const;
    /*!
     */
    void setParams(McpProtocolCancelTaskRequest::Params newParams);

    /*!
     */
    [[nodiscard]] McpProtocolUtils::RequestId id() const;
    /*!
     */
    void setId(const McpProtocolUtils::RequestId &newId);

private:
    McpProtocolUtils::RequestId mId;
    McpProtocolCancelTaskRequest::Params mParams;
};
}
Q_DECLARE_TYPEINFO(TextAutoGenerateTextMcpProtocolCore::McpProtocolCancelTaskRequest, Q_RELOCATABLE_TYPE);
TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolCancelTaskRequest &t);
TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolCancelTaskRequest::Params &t);
