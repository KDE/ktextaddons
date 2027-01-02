/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include "common/mcpbase.h"
#include "common/mcpprotocolsseparser.h"
#include <QJsonValue>
#include <QList>
#include <QPointer>
#include <QUrl>
#include <memory>
class QNetworkAccessManager;
class QNetworkReply;
class QNetworkRequest;
class QTimer;
class QJsonObject;
class McpClientStreamableHttpPluginInterface;
class McpClientStreamableHttp : public TextAutoGenerateTextMcpProtocolCore::McpBase
{
    Q_OBJECT
public:
    explicit McpClientStreamableHttp(McpClientStreamableHttpPluginInterface *interface, QObject *parent = nullptr);
    ~McpClientStreamableHttp() override;

    void connection() override;

    void send(const QJsonObject &obj) override;
    void stop() override;
    // Close stream of request \a id: it's how a request is cancelled with protocol 2026-07-28
    void cancelRequest(const QJsonValue &id);

private:
    // State of the SSE stream returned by a POST
    struct RequestStream {
        TextAutoGenerateTextMcpProtocolCore::McpProtocolSseParser parser;
        // Undefined when we post a notification or a response
        QJsonValue requestId;
        bool isInitializeRequest = false;
        // Stateless request (protocol 2026-07-28): no session, stream can't be resumed
        bool stateless = false;
        bool responseReceived = false;
        int resumeAttempts = 0;
    };
    using RequestStreamPtr = std::shared_ptr<RequestStream>;

    [[nodiscard]] QNetworkRequest createRequest() const;
    [[nodiscard]] QNetworkRequest createStatelessRequest(const QJsonObject &obj, const QString &protocolVersion) const;
    void processEvents(const QList<TextAutoGenerateTextMcpProtocolCore::McpProtocolSseParser::Event> &events, RequestStream *stream = nullptr);
    void processMessage(const QJsonObject &obj, RequestStream *stream = nullptr);
    void processJsonBody(const QByteArray &body, RequestStream *stream = nullptr);
    void postFinished(QNetworkReply *reply, const RequestStreamPtr &stream);
    void requestStreamFinished(const RequestStreamPtr &stream);
    void resumeRequestStream(const RequestStreamPtr &stream);
    void trackReply(QNetworkReply *reply, const QJsonValue &requestId = {});
    void requestFailed(RequestStream *stream, const QString &errorMessage);
    void abortPendingReplies();
    void openEventStream();
    void eventStreamFinished(QNetworkReply *reply);
    void scheduleEventStreamReconnection();
    void sessionExpired();
    void closeEventStream();
    QNetworkAccessManager *const mNetworkAccessManager;
    McpClientStreamableHttpPluginInterface *const mInterface;
    QUrl mUrl;
    // Session id sent by server in initialize answer
    QByteArray mSessionId;
    // Protocol version negotiated during initialize
    QByteArray mProtocolVersion;
    // Optional GET stream used by server to send requests/notifications
    QNetworkReply *mEventStreamReply = nullptr;
    TextAutoGenerateTextMcpProtocolCore::McpProtocolSseParser mEventStreamParser;
    QTimer *const mReconnectTimer;
    // Number of reconnections without receiving data
    int mReconnectAttempts = 0;
    // POST and resumed streams in progress, aborted when we stop
    QList<QPointer<QNetworkReply>> mPendingReplies;
    // Incremented when we stop, invalidates scheduled resumptions
    quint64 mGeneration = 0;
    bool mStarted = false;
};
