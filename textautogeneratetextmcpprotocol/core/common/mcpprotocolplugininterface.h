/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include "textautogeneratetextmcpprotocolcore_export.h"
#include <QObject>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolSettings>
class QJsonObject;
class QJsonValue;
namespace TextAutoGenerateTextMcpProtocolCore
{
/*!
 * \class TextAutoGenerateTextMcpProtocolCore::McpProtocolPluginInterface
 * \inmodule TextAutoGenerateTextMcpProtocolCore
 * \inheaderfile TextAutoGenerateTextMcpProtocolCore/McpProtocolPluginInterface
 */
class TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT McpProtocolPluginInterface : public QObject
{
    Q_OBJECT
public:
    /*!
     */
    explicit McpProtocolPluginInterface(QObject *parent = nullptr);
    /*!
     */
    ~McpProtocolPluginInterface() override;

    /*!
     */
    virtual void start() = 0;
    /*!
     * Stop transport. finished() is emitted when it's stopped.
     */
    virtual void stop() = 0;

    /*!
     */
    void setSettings(const McpProtocolSettings &settings);

    /*!
     */
    [[nodiscard]] virtual bool canStart() const;

    /*!
     */
    virtual void send(const QJsonObject &obj) = 0;

    /*!
     * Stop waiting for the response of request \a id sent with send() (e.g. close its HTTP stream).
     * Return true when transport cancelled it, false when transport can't cancel a request:
     * caller must then send "notifications/cancelled". Default implementation returns false.
     */
    [[nodiscard]] virtual bool cancelRequest(const QJsonValue &id);

    /*!
     */
    [[nodiscard]] McpProtocolSettings protocolSettings() const;

Q_SIGNALS:
    /*!
     */
    void started();
    /*!
     */
    void received(const QJsonObject &obj);
    /*!
     */
    void error(const QString &str);
    /*!
     */
    void finished();

private:
    McpProtocolSettings mProtocolSettings;
};
}
