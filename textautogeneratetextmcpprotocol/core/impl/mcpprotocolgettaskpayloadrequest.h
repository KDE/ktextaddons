/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once
#include "textautogeneratetextmcpprotocolcore_export.h"
#include <QByteArray>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolUtils>

#include <QString>
class QDebug;
class QJsonObject;
namespace TextAutoGenerateTextMcpProtocolCore
{
/*!
 * \class TextAutoGenerateTextMcpProtocolCore::McpProtocolGetTaskPayloadRequest
 * \inmodule TextAutoGenerateTextMcpProtocolCore
 * \inheaderfile TextAutoGenerateTextMcpProtocolCore/McpProtocolGetTaskPayloadRequest
 */
class TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT McpProtocolGetTaskPayloadRequest
{
public:
    /*!
     * \class TextAutoGenerateTextMcpProtocolCore::McpProtocolGetTaskPayloadRequest::Params
     * \inmodule TextAutoGenerateTextMcpProtocolCore
     * \inheaderfile TextAutoGenerateTextMcpProtocolCore/McpProtocolGetTaskPayloadRequest
     */
    struct TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT Params {
        /*!
         */
        QString mTaskId;

        /*!
         */
        [[nodiscard]] bool operator==(const McpProtocolGetTaskPayloadRequest::Params &other) const;
        /*!
         */
        [[nodiscard]] bool isValid() const;

        /*!
         */
        [[nodiscard]] static McpProtocolGetTaskPayloadRequest::Params fromJson(const QJsonObject &obj);
        /*!
         */
        [[nodiscard]] static QJsonObject toJson(const McpProtocolGetTaskPayloadRequest::Params &params);

        /*!
         */
        [[nodiscard]] QString taskId() const;
        /*!
         */
        void setTaskId(const QString &newTaskId);
    };

    /*!
     */
    McpProtocolGetTaskPayloadRequest();

    /*!
     */
    [[nodiscard]] static QByteArray type();

    /*!
     */
    [[nodiscard]] bool operator==(const McpProtocolGetTaskPayloadRequest &other) const;

    /*!
     */
    [[nodiscard]] static McpProtocolGetTaskPayloadRequest fromJson(const QJsonObject &obj);
    /*!
     */
    [[nodiscard]] static QJsonObject toJson(const McpProtocolGetTaskPayloadRequest &request);

    /*!
     */
    [[nodiscard]] McpProtocolUtils::RequestId id() const;
    /*!
     */
    void setId(const McpProtocolUtils::RequestId &newId);

    /*!
     */
    [[nodiscard]] Params params() const;
    /*!
     */
    void setParams(Params newParams);

private:
    McpProtocolUtils::RequestId mId;
    Params mParams;
};
}
Q_DECLARE_TYPEINFO(TextAutoGenerateTextMcpProtocolCore::McpProtocolGetTaskPayloadRequest, Q_RELOCATABLE_TYPE);
TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolGetTaskPayloadRequest &t);
TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolGetTaskPayloadRequest::Params &t);
