/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once
#include "textautogeneratetextmcpprotocolcore_export.h"
#include <QByteArray>
#include <QString>
class QDebug;
class QJsonObject;
namespace TextAutoGenerateTextMcpProtocolCore
{
/*!
 * \class TextAutoGenerateTextMcpProtocolCore::McpProtocolElicitationCompleteNotification
 * \inmodule TextAutoGenerateTextMcpProtocolCore
 * \inheaderfile TextAutoGenerateTextMcpProtocolCore/McpProtocolElicitationCompleteNotification
 */
class TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT McpProtocolElicitationCompleteNotification
{
public:
    /*!
     * \class TextAutoGenerateTextMcpProtocolCore::McpProtocolElicitationCompleteNotification::Params
     * \inmodule TextAutoGenerateTextMcpProtocolCore
     * \inheaderfile TextAutoGenerateTextMcpProtocolCore/McpProtocolElicitationCompleteNotification
     */
    struct TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT Params {
        /*!
         */
        QString mElicitationId;
        /*!
         */
        [[nodiscard]] const QString &elicitationId() const;
        /*!
         */
        void setElicitationId(const QString &newElicitationId);
        /*!
         */
        [[nodiscard]] bool operator==(const McpProtocolElicitationCompleteNotification::Params &other) const;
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
    McpProtocolElicitationCompleteNotification();

    /*!
     */
    [[nodiscard]] static QByteArray type();

    /*!
     */
    [[nodiscard]] bool operator==(const McpProtocolElicitationCompleteNotification &other) const;

    /*!
     */
    [[nodiscard]] static McpProtocolElicitationCompleteNotification fromJson(const QJsonObject &obj);
    /*!
     */
    [[nodiscard]] static QJsonObject toJson(const McpProtocolElicitationCompleteNotification &notification);

    /*!
     */
    [[nodiscard]] Params params() const;
    /*!
     */
    void setParams(Params newParams);

private:
    Params mParams;
};
}
Q_DECLARE_TYPEINFO(TextAutoGenerateTextMcpProtocolCore::McpProtocolElicitationCompleteNotification, Q_RELOCATABLE_TYPE);
TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QDebug operator<<(QDebug d,
                                                             const TextAutoGenerateTextMcpProtocolCore::McpProtocolElicitationCompleteNotification &t);
