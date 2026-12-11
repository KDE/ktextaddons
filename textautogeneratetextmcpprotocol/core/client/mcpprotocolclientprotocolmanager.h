/*
 * SPDX-FileCopyrightText: 2026 Laurent Montel <montel@kde.org>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#pragma once

#include "textautogeneratetextmcpprotocolcore_export.h"
#include <QDateTime>
#include <QDeadlineTimer>
#include <QElapsedTimer>
#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QMap>
#include <QObject>
#include <QSet>
#include <QStringList>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolClientCapabilities>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolDiscoverResult>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolImplementation>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolInitializeResult>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolRoot>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolUtils>
#include <TextAutoGenerateTextMcpProtocolCore/McpServer>
#include <chrono>
#include <optional>
#include <utility>
class QTimer;
namespace TextAutoGenerateTextMcpProtocolCore
{
class McpProtocolClient;
class McpProtocolCompleteRequestParams;
class McpProtocolCreateMessageRequest;
class McpProtocolCreateMessageResult;
class McpProtocolDetailedTask;
class McpProtocolElicitResult;
class McpProtocolError;
class McpProtocolLoggingMessageNotificationParams;
class McpProtocolProgressNotificationParams;
/*!
 * \class TextAutoGenerateTextMcpProtocolCore::McpProtocolClientProtocolManager
 * \inmodule TextAutoGenerateTextMcpProtocolCore
 * \inheaderfile TextAutoGenerateTextMcpProtocolCore/McpProtocolClientProtocolManager
 */
class TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT McpProtocolClientProtocolManager : public QObject
{
    Q_OBJECT
public:
    /*!
     */
    enum class MethodType : uint8_t {
        Unknown = 0,
        Ping,
        ListTools,
        ListPrompts,
        ListResources,
        ResourceTemplates,
        Initialize,
        ServerRequest,
        ServerNotification,
        CallTool,
        GetPrompt,
        ReadResource,
        SubscribeResource,
        UnsubscribeResource,
        Complete,
        SetLoggingLevel,
        Discover,
        RawRequest,
        SubscriptionsListen,
        // Tasks extension: internal requests, responses are not emitted with received()
        GetTask,
        UpdateTask,
        CancelTask,
    };
    Q_ENUM(MethodType)

    /*!
     */
    enum class MessageDirection : uint8_t {
        Sent = 0,
        Received,
    };
    Q_ENUM(MessageDirection)

    /*!
     * \class TextAutoGenerateTextMcpProtocolCore::McpProtocolClientProtocolManager::MessageInfo
     * \inmodule TextAutoGenerateTextMcpProtocolCore
     * \inheaderfile TextAutoGenerateTextMcpProtocolCore/McpProtocolClientProtocolManager
     * Request sent to server or message received from server, emitted with messageLogged().
     */
    struct MessageInfo {
        /*!
         */
        QJsonObject message;
        /*!
         */
        QDateTime dateTime;
        // Numeric JSON-RPC id, -1 for notifications or string id
        /*!
         */
        qint64 identifier = -1;
        /*!
         */
        MethodType type = MethodType::Unknown;
        /*!
         */
        MessageDirection direction = MessageDirection::Sent;
        // Time between request and its response, -1 otherwise
        /*!
         */
        qint64 elapsedMs = -1;
    };

    /*!
     */
    explicit McpProtocolClientProtocolManager(const TextAutoGenerateTextMcpProtocolCore::McpServer &server, QObject *parent = nullptr);
    /*!
     */
    ~McpProtocolClientProtocolManager() override;

    /*!
     */
    void initializeClient();
    /*!
     */
    void stopClient();

    /*!
     * Send request \a type. Return request id, -1 if request was not sent.
     */
    qint64 executeAction(MethodType type);
    /*!
     * Cancel request \a requestId: server is informed and we stop waiting for response.
     */
    void cancelRequest(qint64 requestId, const QString &reason = {});

    /*!
     * Call tool \a name with \a arguments. Server must support tools.
     * Response is emitted with received() and MethodType::CallTool, its "result" can be
     * read with McpProtocolCallToolResult::fromJson(). Return request id, -1 if request was not sent.
     */
    [[nodiscard]] qint64 callTool(const QString &name, const QJsonObject &arguments = {});

    /*!
     * Get prompt \a name with \a arguments. Server must support prompts.
     * Response is emitted with received() and MethodType::GetPrompt, its "result" can be
     * read with McpProtocolGetPromptResult::fromJson(). Return request id, -1 if request was not sent.
     */
    [[nodiscard]] qint64 getPrompt(const QString &name, const QMap<QString, QString> &arguments = {});

    /*!
     * Send \a request as is (e.g. typed by user, for debugging). It must contain a "method".
     * "id" is replaced by an internal id and "jsonrpc" is added if missing. Request is sent as soon as
     * client is started, even before initialization and without checking server capabilities.
     * Response is emitted with received() and MethodType::RawRequest. Return request id, -1 if request was not sent.
     */
    [[nodiscard]] qint64 sendRawRequest(const QJsonObject &request);

    /*!
     * Time to wait for a response. When it expires, request is cancelled and
     * an error response (code -32001) is emitted with received().
     */
    [[nodiscard]] std::chrono::milliseconds requestTimeout() const;
    /*!
     */
    void setRequestTimeout(std::chrono::milliseconds timeout);

    /*!
     * \brief clientName
     * \return
     */
    [[nodiscard]] QString clientName() const;
    /*!
     * \brief setClientName
     * \param newClientName
     */
    void setClientName(const QString &newClientName);

    /*!
     * Return true when requests can be sent: server answered initialize or, with the stateless
     * protocol (2026-07-28), server answered "server/discover".
     */
    [[nodiscard]] bool isInitialized() const;
    /*!
     * Result of the initialize request. Empty with the stateless protocol (see isStateless()):
     * server capabilities are then in discoverResult().
     */
    [[nodiscard]] TextAutoGenerateTextMcpProtocolCore::McpProtocolInitializeResult initializeResult() const;

    /*!
     * Return true when client uses the stateless protocol (2026-07-28): no initialize, each request
     * carries protocol version, client capabilities and client info in its "_meta".
     * It's used when server announces 2026-07-28 in its "server/discover" result.
     * Server can't send requests anymore: it answers tools/call, prompts/get or resources/read with
     * an "input_required" result. elicitationRequested() and samplingRequested() are then emitted as with
     * older protocols, roots are sent automatically, and request is sent again with the answers.
     * received() is only emitted with the final response, with the id returned by the first request.
     */
    [[nodiscard]] bool isStateless() const;

    /*!
     * Result of the "server/discover" request sent when client starts (protocol 2026-07-28).
     * Empty when the server doesn't support it (older server).
     */
    [[nodiscard]] std::optional<TextAutoGenerateTextMcpProtocolCore::McpProtocolDiscoverResult> discoverResult() const;

    /*!
     * Maximum time to wait for the "server/discover" answer before falling back to initialize.
     */
    static constexpr std::chrono::milliseconds discoverTimeout = std::chrono::seconds(5);

    /*!
     * Read resource \a uri. Server must support resources.
     * Response is emitted with received() and MethodType::ReadResource, its "result" can be
     * read with McpProtocolReadResourceResult::fromJson(). Return request id, -1 if request was not sent.
     */
    [[nodiscard]] qint64 readResource(const QString &uri);

    /*!
     * Subscribe to updates of resource \a uri: resourceUpdated() is then emitted when it changes.
     * Server must support resources subscription. Response is emitted with received() and
     * MethodType::SubscribeResource. Return request id, -1 if request was not sent.
     * With the stateless protocol, \a uri is added to the filter of "subscriptions/listen":
     * response is emitted when server acknowledged the new filter.
     */
    [[nodiscard]] qint64 subscribeResource(const QString &uri);
    /*!
     * Stop receiving updates of resource \a uri. Response is emitted with received() and
     * MethodType::UnsubscribeResource. Return request id, -1 if request was not sent.
     * With the stateless protocol, \a uri is removed from the filter of "subscriptions/listen".
     */
    [[nodiscard]] qint64 unsubscribeResource(const QString &uri);

    /*!
     * Ask completion values for an argument of a prompt or of a resource template (\a params).
     * Server must support completions. Response is emitted with received() and MethodType::Complete,
     * its "result" can be read with McpProtocolCompleteResult::fromJson(). Return request id, -1 if request was not sent.
     */
    [[nodiscard]] qint64 complete(const McpProtocolCompleteRequestParams &params);

    /*!
     * Ask server to send log messages with \a level or higher (emitted with loggingMessageReceived()).
     * Server must support logging. Response is emitted with received() and MethodType::SetLoggingLevel.
     * With the stateless protocol, \a level is sent in "_meta" of each request: a ping is sent with it.
     * Return request id, -1 if request was not sent.
     */
    [[nodiscard]] qint64 setLoggingLevel(McpProtocolUtils::LoggingLevel level);

    /*!
     * Return true if "elicitation" capability (form mode) is announced to server.
     */
    [[nodiscard]] bool elicitationSupported() const;
    /*!
     * Announce "elicitation" capability (form mode) to server when \a supported is true.
     * Only enable it when something answers elicitation/create requests (e.g. a dialog),
     * it must be called before initializeClient(). Default is false.
     */
    void setElicitationSupported(bool supported);

    /*!
     * Return true if "elicitation" capability url mode is announced to server.
     */
    [[nodiscard]] bool urlElicitationSupported() const;
    /*!
     * Announce "elicitation" capability url mode to server when \a supported is true.
     * Server can then ask user to open an URL (authorization…): elicitationRequested() is emitted with
     * McpProtocolElicitRequestURLParams. URL must be opened only when user accepted it.
     * It must be called before initializeClient(). Default is false.
     */
    void setUrlElicitationSupported(bool supported);

    /*!
     * Send the answer \a result to the elicitation request \a id received with elicitationRequested().
     */
    void respondToElicitation(const McpProtocolUtils::RequestId &id, const McpProtocolElicitResult &result);

    /*!
     * Return true if "roots" capability is announced to server.
     */
    [[nodiscard]] bool rootsSupported() const;
    /*!
     * Announce "roots" capability to server when \a supported is true: server can then
     * ask for roots() with roots/list. It must be called before initializeClient(). Default is false.
     */
    void setRootsSupported(bool supported);

    /*!
     * Directories (file:// uri) that server is allowed to access.
     */
    [[nodiscard]] QList<McpProtocolRoot> roots() const;
    /*!
     * Set \a roots. When client is initialized, server is informed that list changed.
     */
    void setRoots(const QList<McpProtocolRoot> &roots);

    /*!
     * Return true if "sampling" capability is announced to server.
     */
    [[nodiscard]] bool samplingSupported() const;
    /*!
     * Announce "sampling" capability to server when \a supported is true.
     * Only enable it when something answers sampling/createMessage requests (e.g. LLM after user confirmation),
     * it must be called before initializeClient(). Default is false.
     */
    void setSamplingSupported(bool supported);

    /*!
     * Send the generated message \a result to the sampling request \a id received with samplingRequested().
     */
    void respondToSampling(const McpProtocolUtils::RequestId &id, const McpProtocolCreateMessageResult &result);
    /*!
     * Reject the sampling request \a id received with samplingRequested() (e.g. user refused it).
     */
    void rejectSampling(const McpProtocolUtils::RequestId &id, const QString &message = {});

    /*!
     * Return true if tasks extension ("io.modelcontextprotocol/tasks") is announced to server.
     */
    [[nodiscard]] bool tasksSupported() const;
    /*!
     * Announce tasks extension ("io.modelcontextprotocol/tasks", protocol 2026-07-28) when \a supported is true.
     * Server can then answer tools/call, prompts/get or resources/read with a task: client polls it
     * with "tasks/get" until it ends, answers its input requests with "tasks/update" (elicitationRequested()
     * and samplingRequested() are emitted as for server requests) and received() is emitted with the final
     * result, with the id returned by the first request. cancelRequest() cancels the task ("tasks/cancel").
     * taskStatusChanged() informs about progress. Default is false.
     */
    void setTasksSupported(bool supported);

    /*!
     * Protocol version requested by client. McpProtocolUtils::ProtocolVersion::Unknown (default)
     * negotiates the newest one supported by server.
     */
    [[nodiscard]] McpProtocolUtils::ProtocolVersion protocolVersion() const;
    /*!
     * Request protocol \a version when client starts. With McpProtocolUtils::ProtocolVersion::Unknown (default),
     * "server/discover" is sent and initialize is used when server doesn't support protocol 2026-07-28.
     * With a version negotiated with initialize, initialize is sent with this version: server can answer
     * with another version it supports. With protocol 2026-07-28, client stops when server doesn't support it.
     * It must be called before initializeClient().
     */
    void setProtocolVersion(McpProtocolUtils::ProtocolVersion version);

    /*!
     * Interval between two "tasks/get" requests when server doesn't suggest one.
     */
    static constexpr std::chrono::milliseconds defaultTaskPollInterval = std::chrono::seconds(1);

    /*!
     * \brief serverSupports
     * \param type
     * \return
     */
    [[nodiscard]] bool serverSupports(MethodType type) const;

    /*!
     * \brief setServer
     * \param server
     */
    [[nodiscard]] bool setServer(const TextAutoGenerateTextMcpProtocolCore::McpServer &server);

Q_SIGNALS:
    /*!
     * \brief started
     */
    void started();
    /*!
     * \brief initialized
     */
    void initialized();
    /*!
     * \brief received
     * \param obj
     * \param type
     */
    void received(const QJsonObject &obj, McpProtocolClientProtocolManager::MethodType type);
    /*!
     * \brief error
     * \param str
     */
    void error(const QString &str);
    /*!
     * \brief finished
     */
    void finished();
    /*!
     * Server informed that list of tools changed: call executeAction(MethodType::ListTools) to update it.
     */
    void toolsListChanged();
    /*!
     * Server informed that list of prompts changed.
     */
    void promptsListChanged();
    /*!
     * Server informed that list of resources changed.
     */
    void resourcesListChanged();
    /*!
     * Subscribed resource \a uri changed: call readResource() to get new content.
     */
    void resourceUpdated(const QString &uri);

    /*!
     * Server sent a log message (notifications/message).
     */
    void loggingMessageReceived(const TextAutoGenerateTextMcpProtocolCore::McpProtocolLoggingMessageNotificationParams &params);

    /*!
     * Server informed about progress of request \a requestId (id returned by callTool()).
     * Request timeout is restarted on each progress notification.
     */
    void progressReceived(qint64 requestId, const TextAutoGenerateTextMcpProtocolCore::McpProtocolProgressNotificationParams &params);

    /*!
     * Server requested user input: answer it with respondToElicitation().
     * Without any receiver connected, the request is declined automatically.
     */
    void elicitationRequested(const McpProtocolUtils::RequestId &id, const McpProtocolElicitRequest &request);

    /*!
     * Server requested a LLM generation: answer it with respondToSampling() or rejectSampling().
     * Without any receiver connected, the request is rejected automatically.
     */
    void samplingRequested(const McpProtocolUtils::RequestId &id, const McpProtocolCreateMessageRequest &request);

    /*!
     * Server cancelled elicitation or sampling request \a id: close dialog, answer is not sent anymore.
     */
    void userRequestCancelled(const McpProtocolUtils::RequestId &id);

    /*!
     * Server informs that the url mode elicitation \a elicitationId is completed (user finished interaction in browser).
     */
    void elicitationCompleted(const QString &elicitationId);

    /*!
     * Request \a requestId (id returned by callTool()…) continues as a task, or its status changed.
     * Emitted until task ends: received() is then emitted with its result.
     */
    void taskStatusChanged(qint64 requestId, const TextAutoGenerateTextMcpProtocolCore::McpProtocolDetailedTask &task);

    /*!
     * Emitted for each request sent to server and for each message received from server
     * (raw message, before pagination is merged). Useful to inspect traffic.
     */
    void messageLogged(const TextAutoGenerateTextMcpProtocolCore::McpProtocolClientProtocolManager::MessageInfo &info);

private:
    struct PendingRequest {
        MethodType type = MethodType::Unknown;
        QDeadlineTimer deadline;
        // Time since request was sent
        QElapsedTimer elapsed;
        // Id returned to caller: list requests use several requests (one by page)
        qint64 originalId = 0;
        // Pagination
        std::optional<QString> cursor;
        QJsonArray items;
        int pageCount = 0;
        // Request sent (without stateless "_meta"): sent again with answers of "input_required" result
        QJsonObject request;
        // Number of "input_required" results received for this request
        int inputRounds = 0;
    };
    // Request waiting for answers of the "input_required" result of server (protocol 2026-07-28)
    struct InputRound {
        PendingRequest pending;
        // Answers sent in "inputResponses", by key of "inputRequests"
        QJsonObject responses;
        // Opaque value sent back as is
        std::optional<QString> requestState;
        // Input requests not answered yet
        int remaining = 0;
    };
    // Request continued as a task (tasks extension), by id returned to caller
    struct TaskInfo {
        // First request: its type and the id returned to caller
        PendingRequest pending;
        QString taskId;
        McpProtocolUtils::TaskStatus status = McpProtocolUtils::TaskStatus::Unknown;
        std::optional<QString> statusMessage;
        std::optional<qint64> pollIntervalMs;
        std::optional<qint64> ttlMs;
        // Time since task was created
        QElapsedTimer elapsed;
        // Keys of "inputRequests" already handled: same request can be received in several polls
        QSet<QString> handledInputKeys;
        // "tasks/get" or "tasks/update" in progress
        bool requestInProgress = false;
        // Consecutive "tasks/get" failures
        int pollFailures = 0;
        // Only the last scheduled poll is sent
        quint64 pollGeneration = 0;
    };
    [[nodiscard]] TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT qint64 ping();
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT qint64 listRequest(MethodType type);
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT qint64 listRequest(MethodType type, PendingRequest pending);
    [[nodiscard]] TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT bool processPaginatedResponse(QJsonObject &obj, PendingRequest &pending);
    [[nodiscard]] TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT static QString listKey(MethodType type);
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT void initialize();
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT void discover();
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT void discoverResponseReceived(const QJsonObject &obj);
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT void discoverFailed();
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT void startStateless();
    [[nodiscard]] TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT QJsonObject addStatelessMeta(const QJsonObject &request) const;
    [[nodiscard]] TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT qint64 statelessSubscriptionRequest(const QString &uri, MethodType type);
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT void openListen();
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT void closeListen();
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT void listenResponseReceived(const QJsonObject &obj, const PendingRequest &pending);
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT void subscriptionsAcknowledged(const QJsonObject &obj);
    [[nodiscard]] TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT static bool isInputRequired(const QJsonObject &obj, MethodType type);
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT void inputRequiredReceived(const QJsonObject &obj, PendingRequest pending);
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT void handleInputRequest(qint64 originalId, const QString &key, const QJsonObject &inputRequest);
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT void setInputResponse(qint64 originalId, const QString &key, const std::optional<QJsonObject> &response);
    [[nodiscard]] TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT bool answerInputRequest(const McpProtocolUtils::RequestId &id,
                                                                                        const std::optional<QJsonObject> &response);
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT void retryWithInputs(const InputRound &round);
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT void cancelInputRound(qint64 originalId);
    [[nodiscard]] TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT bool isTaskResult(const QJsonObject &obj, MethodType type) const;
    [[nodiscard]] TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT static bool isTaskRequest(MethodType type);
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT void taskCreated(const QJsonObject &obj, PendingRequest pending);
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT void taskUpdated(qint64 originalId, const McpProtocolDetailedTask &task);
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT void taskResponseReceived(const QJsonObject &obj, const PendingRequest &pending);
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT void taskRequestFailed(qint64 originalId, MethodType requestType, const McpProtocolError &error);
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT void taskNotificationReceived(const QJsonObject &obj);
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT void handleTaskInputRequests(qint64 originalId, const QJsonObject &inputRequests);
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT void scheduleTaskPoll(qint64 originalId);
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT void pollTask(qint64 originalId);
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT void sendTaskUpdate(qint64 originalId, const QJsonObject &inputResponses);
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT void finishTask(qint64 originalId, const QJsonObject &response);
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT void failTask(qint64 originalId, const McpProtocolError &error);
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT void abortTask(qint64 originalId, const McpProtocolError &error);
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT void cancelTask(qint64 originalId);
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT std::optional<TaskInfo> removeTask(qint64 originalId);
    [[nodiscard]] TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT bool elicitationModeSupported(const QJsonObject &params) const;
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT void finishSubscriptionChanges(const std::optional<QJsonValue> &error = std::nullopt);
    [[nodiscard]] TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT TextAutoGenerateTextMcpProtocolCore::McpProtocolClientCapabilities clientCapabilities() const;
    [[nodiscard]] TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT TextAutoGenerateTextMcpProtocolCore::McpProtocolImplementation clientInfo() const;
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT void sendInitializedNotification();
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT void sendResult(const McpProtocolUtils::RequestId &id, const QJsonObject &result);
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT void sendError(const McpProtocolUtils::RequestId &id, int code, const QString &message);
    [[nodiscard]] TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT bool takePendingUserRequest(const McpProtocolUtils::RequestId &id);
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT void slotReceived(const QJsonObject &obj);
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT void slotFinished();
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT void initializeResponseReceived(const QJsonObject &obj);
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT void answerServerRequest(const QJsonObject &obj);
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT void serverNotificationReceived(const QJsonObject &obj);
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT void progressNotificationReceived(const QJsonObject &obj);
    [[nodiscard]] TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT qint64 resourceSubscriptionRequest(const QString &uri, MethodType type);
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT qint64 sendRequest(const QJsonObject &request, qint64 identifier, MethodType type);
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT qint64 sendRequest(const QJsonObject &request, qint64 identifier, MethodType type, PendingRequest pending);
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT void sendCancelledNotification(qint64 identifier, const QString &reason);
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT void checkTimeouts();
    TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT void logReceivedMessage(const QJsonObject &message);
    [[nodiscard]] TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_NO_EXPORT qint64 requestId();

    QString mClientName;

    qint64 mRequestIdentifier = 0;
    bool mClientStarted = false;
    bool mInitialized = false;
    TextAutoGenerateTextMcpProtocolCore::McpProtocolInitializeResult mInitializeResult;
    std::optional<TextAutoGenerateTextMcpProtocolCore::McpProtocolDiscoverResult> mDiscoverResult;
    // "server/discover" probe in progress
    bool mDiscovering = false;
    // Protocol 2026-07-28: no initialize, state is sent in "_meta" of each request
    bool mStateless = false;
    // Stateless protocol: log level sent in "_meta" of each request
    std::optional<McpProtocolUtils::LoggingLevel> mLogLevel;
    // Stateless protocol: "subscriptions/listen" request in progress, -1 if none.
    // Server sends list changes and resource updates in its stream.
    qint64 mListenRequestId = -1;
    // Stateless protocol: subscribed resources, sent in filter of "subscriptions/listen"
    QStringList mResourceSubscriptions;
    // Stateless protocol: subscribe/unsubscribe requests answered when server acknowledged new filter
    QList<std::pair<qint64, MethodType>> mPendingSubscriptionChanges;
    // Stateless protocol: requests waiting for input answers, by id returned to caller
    QHash<qint64, InputRound> mInputRounds;
    // Stateless protocol: elicitation/sampling ids emitted to user -> (id returned to caller, key of input request)
    QHash<QString, std::pair<qint64, QString>> mInputUserRequests;
    TextAutoGenerateTextMcpProtocolCore::McpServer mServer;
    TextAutoGenerateTextMcpProtocolCore::McpProtocolClient *mClient = nullptr;
    QHash<qint64, PendingRequest> mPendingRequests;
    std::chrono::milliseconds mRequestTimeout = std::chrono::seconds(60);
    QTimer *const mTimeoutTimer;
    // Elicitation/sampling requests waiting for user answer: requests don't time out meanwhile
    QList<McpProtocolUtils::RequestId> mPendingUserRequests;
    QList<McpProtocolRoot> mRoots;
    bool mElicitationSupported = false;
    bool mUrlElicitationSupported = false;
    bool mRootsSupported = false;
    bool mSamplingSupported = false;
    bool mTasksSupported = false;
    McpProtocolUtils::ProtocolVersion mProtocolVersion = McpProtocolUtils::ProtocolVersion::Unknown;
    // Tasks extension: requests continued as a task, by id returned to caller
    QHash<qint64, TaskInfo> mTasks;
};
}
Q_DECLARE_METATYPE(TextAutoGenerateTextMcpProtocolCore::McpProtocolClientProtocolManager::MessageInfo)
