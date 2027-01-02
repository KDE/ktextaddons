/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once
#include "textautogeneratetextmcpprotocolcore_export.h"
#include <QObject>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolPlugin>
class QJsonObject;
class QJsonValue;
namespace TextAutoGenerateTextMcpProtocolCore
{
class McpProtocolPluginInterface;
class McpProtocolSettings;
/*!
 * \class TextAutoGenerateTextMcpProtocolCore::McpProtocolClient
 * \inmodule TextAutoGenerateTextMcpProtocolCore
 * \inheaderfile TextAutoGenerateTextMcpProtocolCore/McpProtocolClient
 */
class TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT McpProtocolClient : public QObject
{
    Q_OBJECT
public:
    /*!
     */
    explicit McpProtocolClient(TextAutoGenerateTextMcpProtocolCore::McpProtocolPlugin::TransportType protocolType, QObject *parent = nullptr);
    /*!
     */
    ~McpProtocolClient() override;

    /*!
     */
    [[nodiscard]] TextAutoGenerateTextMcpProtocolCore::McpProtocolPlugin::TransportType protocolType() const;
    /*!
     */
    void setSettings(const McpProtocolSettings &settings);

    /*!
     */
    void start();
    /*!
     */
    void stop();

    /*!
     */
    [[nodiscard]] bool canStart() const;

    /*!
     */
    void notify(const QJsonObject &obj);
    /*!
     */
    void request(const QJsonObject &obj);
    /*!
     */
    void respond(const QJsonObject &obj);
    /*!
     * Ask transport to stop waiting for the response of request \a id.
     * Return false when transport can't cancel it: "notifications/cancelled" must then be sent.
     */
    [[nodiscard]] bool cancelRequest(const QJsonValue &id);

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
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT void emitNotificationOrRequest(const QJsonObject &obj);
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT void loadPlugin();
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT void initialize();
    const TextAutoGenerateTextMcpProtocolCore::McpProtocolPlugin::TransportType mProtocolType;
    McpProtocolPlugin *mPlugin = nullptr;
    McpProtocolPluginInterface *mPluginInterface = nullptr;
};
}
