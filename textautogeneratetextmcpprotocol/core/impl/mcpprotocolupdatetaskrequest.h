/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once
#include "textautogeneratetextmcpprotocolcore_export.h"
#include <QByteArray>
#include <QJsonObject>
#include <QString>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolUtils>
class QDebug;
namespace TextAutoGenerateTextMcpProtocolCore
{
/*!
 * \class TextAutoGenerateTextMcpProtocolCore::McpProtocolUpdateTaskRequest
 * \inmodule TextAutoGenerateTextMcpProtocolCore
 * \inheaderfile TextAutoGenerateTextMcpProtocolCore/McpProtocolUpdateTaskRequest
 *
 * "tasks/update" request of the tasks extension (protocol 2026-07-28): answers to the
 * "inputRequests" of a task with status input_required.
 */
class TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT McpProtocolUpdateTaskRequest
{
public:
    /*!
     * \class TextAutoGenerateTextMcpProtocolCore::McpProtocolUpdateTaskRequest::Params
     * \inmodule TextAutoGenerateTextMcpProtocolCore
     * \inheaderfile TextAutoGenerateTextMcpProtocolCore/McpProtocolUpdateTaskRequest
     */
    struct TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT Params {
        /*!
         */
        QString mTaskId;
        /*!
         */
        QJsonObject mInputResponses;

        /*!
         */
        [[nodiscard]] bool operator==(const McpProtocolUpdateTaskRequest::Params &other) const;

        /*!
         */
        [[nodiscard]] static McpProtocolUpdateTaskRequest::Params fromJson(const QJsonObject &obj);
        /*!
         */
        [[nodiscard]] static QJsonObject toJson(const McpProtocolUpdateTaskRequest::Params &params);

        /*!
         */
        [[nodiscard]] QString taskId() const;
        /*!
         */
        void setTaskId(const QString &newTaskId);

        /*!
         * Answers, by key of "inputRequests" of the task.
         */
        [[nodiscard]] QJsonObject inputResponses() const;
        /*!
         */
        void setInputResponses(const QJsonObject &newInputResponses);
    };

    /*!
     */
    McpProtocolUpdateTaskRequest();

    /*!
     */
    [[nodiscard]] static QByteArray type();
    /*!
     */
    [[nodiscard]] bool operator==(const McpProtocolUpdateTaskRequest &other) const;

    /*!
     */
    [[nodiscard]] static McpProtocolUpdateTaskRequest fromJson(const QJsonObject &obj);
    /*!
     */
    [[nodiscard]] static QJsonObject toJson(const McpProtocolUpdateTaskRequest &request);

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
Q_DECLARE_TYPEINFO(TextAutoGenerateTextMcpProtocolCore::McpProtocolUpdateTaskRequest, Q_RELOCATABLE_TYPE);
TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolUpdateTaskRequest &t);
TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolUpdateTaskRequest::Params &t);
