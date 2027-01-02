/*
 * SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "mcpprotocolclientprotocolmanager.h"
#include "textautogeneratetextmcpprotocol_core_debug.h"
#include "textautogeneratetextmcpprotocolcore_version.h"
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolCreateMessageRequest>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolCreateMessageRequestParams>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolCreateMessageResult>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolDetailedTask>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolElicitRequest>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolElicitRequestFormParams>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolElicitRequestURLParams>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolElicitResult>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolElicitationCompleteNotification>

#include <KLocalizedString>
#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonObject>
#include <QMetaMethod>
#include <QTimer>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolCallToolRequest>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolCancelTaskRequest>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolCancelledNotification>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolClient>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolClientCapabilities>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolCompleteRequest>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolDiscoverRequest>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolGetPromptRequest>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolGetTaskRequest>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolInitializeRequest>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolInitializeRequestParams>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolInitializedNotification>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolJSONRPCErrorResponse>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolJSONRPCResultResponse>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolListPromptsRequest>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolListResourceTemplatesRequest>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolListResourcesRequest>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolListRootsRequest>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolListRootsResult>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolListToolsRequest>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolLoggingMessageNotification>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolPingRequest>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolProgressNotification>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolPromptListChangedNotification>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolReadResourceRequest>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolRequestMeta>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolResourceListChangedNotification>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolResourceUpdatedNotification>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolRootsListChangedNotification>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolSetLevelRequest>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolSubscribeRequest>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolSubscriptionsAcknowledgedNotification>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolSubscriptionsListenRequest>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolToolListChangedNotification>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolUnsubscribeRequest>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolUpdateTaskRequest>
using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;
namespace
{
// Avoid infinite loop when server always returns a cursor
constexpr int maxPages = 100;
// "subscriptions/listen" closed by server sooner is not opened again: avoid infinite loop
constexpr qint64 minListenDurationMs = 1000;
// Server can ask input again and again: stop after this number of "input_required" results
constexpr int maxInputRounds = 10;
// Tasks extension: task fails after this number of consecutive "tasks/get" failures
constexpr int maxTaskPollFailures = 3;
// Tasks extension: don't poll more often, even if server asks it
constexpr qint64 minTaskPollIntervalMs = 100;
// Tasks extension: notification sent by server with the new state of a task
constexpr QLatin1StringView taskNotificationMethod{"notifications/tasks"};
// JSON-RPC error codes
constexpr int invalidParamsErrorCode = -32602;
constexpr int internalErrorCode = -32603;
constexpr int methodNotFoundErrorCode = -32601;
constexpr int missingRequiredClientCapabilityErrorCode = -32021;

McpProtocolError makeError(int code, const QString &message)
{
    McpProtocolError mcpError;
    mcpError.setCode(code);
    mcpError.setMessage(message);
    return mcpError;
}

QJsonObject errorResponse(qint64 identifier, const McpProtocolError &mcpError)
{
    McpProtocolJSONRPCErrorResponse response;
    response.setId(McpProtocolUtils::RequestId(identifier));
    response.setError(mcpError);
    return McpProtocolJSONRPCErrorResponse::toJson(response);
}
}
McpProtocolClientProtocolManager::McpProtocolClientProtocolManager(const TextAutoGenerateTextMcpProtocolCore::McpServer &server, QObject *parent)
    : QObject{parent}
    , mServer(server)
    , mTimeoutTimer(new QTimer(this))
{
    connect(mTimeoutTimer, &QTimer::timeout, this, &McpProtocolClientProtocolManager::checkTimeouts);
}

McpProtocolClientProtocolManager::~McpProtocolClientProtocolManager() = default;

qint64 McpProtocolClientProtocolManager::requestId()
{
    mRequestIdentifier++;
    return mRequestIdentifier;
}

qint64 McpProtocolClientProtocolManager::executeAction(MethodType type)
{
    if (!mClient || !mClientStarted) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Client was not initialized";
        return -1;
    }
    // Only ping is allowed before the server answered the initialize request
    if (!mInitialized && type != MethodType::Ping) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Initialization not finished. Can't execute" << type;
        return -1;
    }
    if (!serverSupports(type)) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Server doesn't support" << type;
        return -1;
    }
    switch (type) {
    case MethodType::Ping:
        return ping();
    case MethodType::GetPrompt:
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Use getPrompt() to get a prompt.";
        break;
    case MethodType::ListTools:
    case MethodType::ListPrompts:
    case MethodType::ResourceTemplates:
    case MethodType::ListResources:
        return listRequest(type);
    case MethodType::ReadResource:
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Use readResource() to get a resource.";
        break;
    case MethodType::SubscribeResource:
    case MethodType::UnsubscribeResource:
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Use subscribeResource()/unsubscribeResource() to follow a resource.";
        break;
    case MethodType::Complete:
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Use complete() to get completion values.";
        break;
    case MethodType::SetLoggingLevel:
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Use setLoggingLevel() to change logging level.";
        break;
    case MethodType::CallTool:
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Use callTool() to call a tool.";
        break;
    case MethodType::RawRequest:
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Use sendRawRequest() to send a raw request.";
        break;
    case MethodType::Initialize:
    case MethodType::Discover:
    case MethodType::SubscriptionsListen:
    case MethodType::ServerRequest:
    case MethodType::ServerNotification:
    case MethodType::GetTask:
    case MethodType::UpdateTask:
    case MethodType::CancelTask:
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "It's a bug. MethodType" << type << "can't be executed by client.";
        break;
    case MethodType::Unknown:
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "It's a bug. MethodType::Unknown must not used.";
        break;
    }
    return -1;
}

qint64 McpProtocolClientProtocolManager::getPrompt(const QString &name, const QMap<QString, QString> &arguments)
{
    if (!mClient || !mInitialized) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Initialization not finished. Can't get prompt" << name;
        return -1;
    }
    if (!serverSupports(MethodType::GetPrompt)) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Server doesn't support prompts. Can't get prompt" << name;
        return -1;
    }
    if (name.isEmpty()) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Prompt name is empty";
        return -1;
    }
    McpProtocolGetPromptRequestParams params;
    params.setName(name);
    if (!arguments.isEmpty()) {
        params.setArguments(arguments);
    }
    McpProtocolGetPromptRequest request;
    const qint64 identifier = requestId();
    request.setId(identifier);
    request.setParams(std::move(params));
    return sendRequest(McpProtocolGetPromptRequest::toJson(request), identifier, MethodType::GetPrompt);
}

qint64 McpProtocolClientProtocolManager::readResource(const QString &url)
{
    if (!mClient || !mInitialized) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Initialization not finished. Can't get resource" << url;
        return -1;
    }
    if (!serverSupports(MethodType::ReadResource)) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Server doesn't support resource. Can't get resource" << url;
        return -1;
    }
    if (url.isEmpty()) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "resource url is empty";
        return -1;
    }
    McpProtocolReadResourceRequestParams params;
    params.setUri(url);
    McpProtocolReadResourceRequest request;
    const qint64 identifier = requestId();
    request.setId(identifier);
    request.setParams(params);
    return sendRequest(McpProtocolReadResourceRequest::toJson(request), identifier, MethodType::ReadResource);
}

qint64 McpProtocolClientProtocolManager::subscribeResource(const QString &uri)
{
    return resourceSubscriptionRequest(uri, MethodType::SubscribeResource);
}

qint64 McpProtocolClientProtocolManager::unsubscribeResource(const QString &uri)
{
    return resourceSubscriptionRequest(uri, MethodType::UnsubscribeResource);
}

qint64 McpProtocolClientProtocolManager::resourceSubscriptionRequest(const QString &uri, MethodType type)
{
    if (!mClient || !mInitialized) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Initialization not finished. Can't execute" << type << uri;
        return -1;
    }
    if (!serverSupports(type)) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Server doesn't support resource subscription. Can't execute" << type << uri;
        return -1;
    }
    if (uri.isEmpty()) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "resource uri is empty";
        return -1;
    }
    if (mStateless) {
        return statelessSubscriptionRequest(uri, type);
    }
    const qint64 identifier = requestId();
    QJsonObject request;
    if (type == MethodType::SubscribeResource) {
        McpProtocolSubscribeRequestParams params;
        params.setUri(uri);
        McpProtocolSubscribeRequest subscribeRequest;
        subscribeRequest.setId(identifier);
        subscribeRequest.setParams(params);
        request = McpProtocolSubscribeRequest::toJson(subscribeRequest);
    } else {
        McpProtocolUnsubscribeRequestParams params;
        params.setUri(uri);
        McpProtocolUnsubscribeRequest unsubscribeRequest;
        unsubscribeRequest.setId(identifier);
        unsubscribeRequest.setParams(params);
        request = McpProtocolUnsubscribeRequest::toJson(unsubscribeRequest);
    }
    return sendRequest(request, identifier, type);
}

qint64 McpProtocolClientProtocolManager::complete(const McpProtocolCompleteRequestParams &params)
{
    if (!mClient || !mInitialized) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Initialization not finished. Can't ask completion" << params;
        return -1;
    }
    if (!serverSupports(MethodType::Complete)) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Server doesn't support completions. Can't ask completion" << params;
        return -1;
    }
    if (!params.isValid()) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Invalid completion params" << params;
        return -1;
    }
    McpProtocolCompleteRequest request;
    const qint64 identifier = requestId();
    request.setId(identifier);
    request.setParams(params);
    return sendRequest(McpProtocolCompleteRequest::toJson(request), identifier, MethodType::Complete);
}

qint64 McpProtocolClientProtocolManager::setLoggingLevel(McpProtocolUtils::LoggingLevel level)
{
    if (!mClient || !mInitialized) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG)
            << "Initialization not finished. Can't set logging level" << McpProtocolUtils::convertLoggingLevelToString(level);
        return -1;
    }
    if (!serverSupports(MethodType::SetLoggingLevel)) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG)
            << "Server doesn't support logging. Can't set logging level" << McpProtocolUtils::convertLoggingLevelToString(level);
        return -1;
    }
    if (level == McpProtocolUtils::LoggingLevel::Unknown) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Invalid logging level";
        return -1;
    }
    if (mStateless) {
        // Protocol 2026-07-28 removed logging/setLevel: level is sent in "_meta" of each request
        mLogLevel = level;
        McpProtocolPingRequest pingRequest;
        const qint64 identifier = requestId();
        pingRequest.setId(identifier);
        return sendRequest(McpProtocolPingRequest::toJson(pingRequest), identifier, MethodType::SetLoggingLevel);
    }
    McpProtocolSetLevelRequestParams params;
    params.setLevel(level);
    McpProtocolSetLevelRequest request;
    const qint64 identifier = requestId();
    request.setId(identifier);
    request.setParams(params);
    return sendRequest(McpProtocolSetLevelRequest::toJson(request), identifier, MethodType::SetLoggingLevel);
}

bool McpProtocolClientProtocolManager::elicitationSupported() const
{
    return mElicitationSupported;
}

void McpProtocolClientProtocolManager::setElicitationSupported(bool supported)
{
    mElicitationSupported = supported;
}

bool McpProtocolClientProtocolManager::urlElicitationSupported() const
{
    return mUrlElicitationSupported;
}

void McpProtocolClientProtocolManager::setUrlElicitationSupported(bool supported)
{
    mUrlElicitationSupported = supported;
}

bool McpProtocolClientProtocolManager::takePendingUserRequest(const McpProtocolUtils::RequestId &id)
{
    if (!mPendingUserRequests.removeOne(id)) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "No pending user request:" << McpProtocolUtils::requestIdToJson(id);
        return false;
    }
    if (mPendingUserRequests.isEmpty()) {
        // User answered: give server full timeout to answer pending requests
        for (auto &pending : mPendingRequests) {
            // subscriptions/listen never times out
            if (pending.type != MethodType::SubscriptionsListen) {
                pending.deadline = QDeadlineTimer(mRequestTimeout);
            }
        }
    }
    return true;
}

void McpProtocolClientProtocolManager::respondToElicitation(const McpProtocolUtils::RequestId &id, const McpProtocolElicitResult &result)
{
    if (takePendingUserRequest(id) && !answerInputRequest(id, McpProtocolElicitResult::toJson(result))) {
        sendResult(id, McpProtocolElicitResult::toJson(result));
    }
}

bool McpProtocolClientProtocolManager::samplingSupported() const
{
    return mSamplingSupported;
}

void McpProtocolClientProtocolManager::setSamplingSupported(bool supported)
{
    mSamplingSupported = supported;
}

void McpProtocolClientProtocolManager::respondToSampling(const McpProtocolUtils::RequestId &id, const McpProtocolCreateMessageResult &result)
{
    if (takePendingUserRequest(id) && !answerInputRequest(id, McpProtocolCreateMessageResult::toJson(result))) {
        sendResult(id, McpProtocolCreateMessageResult::toJson(result));
    }
}

void McpProtocolClientProtocolManager::rejectSampling(const McpProtocolUtils::RequestId &id, const QString &message)
{
    // "inputResponses" can't contain an error: answer is not sent, server decides what to do
    if (takePendingUserRequest(id) && !answerInputRequest(id, std::nullopt)) {
        // Spec uses -1 when user rejected sampling request
        sendError(id, -1, message.isEmpty() ? u"User rejected sampling request"_s : message);
    }
}

bool McpProtocolClientProtocolManager::tasksSupported() const
{
    return mTasksSupported;
}

void McpProtocolClientProtocolManager::setTasksSupported(bool supported)
{
    mTasksSupported = supported;
}

McpProtocolUtils::ProtocolVersion McpProtocolClientProtocolManager::protocolVersion() const
{
    return mProtocolVersion;
}

void McpProtocolClientProtocolManager::setProtocolVersion(McpProtocolUtils::ProtocolVersion version)
{
    mProtocolVersion = version;
}

bool McpProtocolClientProtocolManager::rootsSupported() const
{
    return mRootsSupported;
}

void McpProtocolClientProtocolManager::setRootsSupported(bool supported)
{
    mRootsSupported = supported;
}

QList<McpProtocolRoot> McpProtocolClientProtocolManager::roots() const
{
    return mRoots;
}

void McpProtocolClientProtocolManager::setRoots(const QList<McpProtocolRoot> &roots)
{
    if (mRoots == roots) {
        return;
    }
    mRoots = roots;
    // Roots are not announced with the stateless protocol
    if (mRootsSupported && mInitialized && !mStateless) {
        const McpProtocolRootsListChangedNotification notification;
        mClient->notify(McpProtocolRootsListChangedNotification::toJson(notification));
    }
}

void McpProtocolClientProtocolManager::sendError(const McpProtocolUtils::RequestId &id, int code, const QString &message)
{
    McpProtocolError mcpError;
    mcpError.setCode(code);
    mcpError.setMessage(message);
    McpProtocolJSONRPCErrorResponse response;
    response.setId(id);
    response.setError(std::move(mcpError));
    mClient->respond(McpProtocolJSONRPCErrorResponse::toJson(response));
}

void McpProtocolClientProtocolManager::sendResult(const McpProtocolUtils::RequestId &id, const QJsonObject &result)
{
    McpProtocolJSONRPCResultResponse response;
    response.setId(id);
    response.setResult(McpProtocolResult::fromJson(result));
    mClient->respond(McpProtocolJSONRPCResultResponse::toJson(response));
}

qint64 McpProtocolClientProtocolManager::sendRequest(const QJsonObject &request, qint64 identifier, MethodType type)
{
    return sendRequest(request, identifier, type, PendingRequest());
}

qint64 McpProtocolClientProtocolManager::sendRequest(const QJsonObject &request, qint64 identifier, MethodType type, PendingRequest pending)
{
    pending.type = type;
    pending.deadline = QDeadlineTimer(mRequestTimeout);
    if (pending.originalId == 0) {
        pending.originalId = identifier;
    }
    pending.elapsed.start();
    pending.request = request;
    const qint64 originalId = pending.originalId;
    // Register before sending: transport can answer synchronously
    mPendingRequests.insert(identifier, std::move(pending));
    const QJsonObject message = mStateless ? addStatelessMeta(request) : request;
    MessageInfo info;
    info.message = message;
    info.dateTime = QDateTime::currentDateTime();
    info.identifier = identifier;
    info.type = type;
    info.direction = MessageDirection::Sent;
    Q_EMIT messageLogged(info);
    if (!mTimeoutTimer->isActive()) {
        mTimeoutTimer->start(std::min(mRequestTimeout, std::chrono::milliseconds(1000)));
    }
    mClient->request(message);
    return originalId;
}

void McpProtocolClientProtocolManager::checkTimeouts()
{
    if (!mPendingUserRequests.isEmpty()) {
        // Server waits for user answer before answering pending requests
        return;
    }
    QList<qint64> expired;
    for (auto it = mPendingRequests.cbegin(); it != mPendingRequests.cend(); ++it) {
        if (it->deadline.hasExpired()) {
            expired.append(it.key());
        }
    }
    for (const qint64 identifier : std::as_const(expired)) {
        // A slot connected to received() can stop client or cancel requests
        const auto it = mPendingRequests.constFind(identifier);
        if (it == mPendingRequests.cend()) {
            continue;
        }
        const PendingRequest pending = *it;
        mPendingRequests.erase(it);
        const MethodType type = pending.type;
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Request timed out:" << identifier << type;
        if (type == MethodType::Discover) {
            // Older server can ignore unknown requests before initialize: no cancel notification
            discoverFailed();
            continue;
        }
        if (type == MethodType::Initialize) {
            // Initialize request must not be cancelled: stop client
            Q_EMIT error(i18n("Initialize request timed out."));
            mClient->stop();
            return;
        }
        sendCancelledNotification(identifier, u"Request timed out"_s);
        // Let caller know that request failed
        McpProtocolError mcpError;
        mcpError.setCode(-32001); // Request timeout
        mcpError.setMessage(i18n("Request timed out."));
        if (isTaskRequest(type)) {
            // Task continues on server side: poll it again
            taskRequestFailed(pending.originalId, type, mcpError);
            continue;
        }
        McpProtocolJSONRPCErrorResponse response;
        response.setId(McpProtocolUtils::RequestId(pending.originalId));
        response.setError(std::move(mcpError));
        Q_EMIT received(McpProtocolJSONRPCErrorResponse::toJson(response), type);
    }
    if (mPendingRequests.isEmpty()) {
        mTimeoutTimer->stop();
    }
}

bool McpProtocolClientProtocolManager::serverSupports(MethodType type) const
{
    // Server must declare capability before we use it
    const McpProtocolServerCapabilities capabilities =
        mStateless && mDiscoverResult.has_value() ? mDiscoverResult->capabilities() : mInitializeResult.capabilities();
    switch (type) {
    case MethodType::ListTools:
    case MethodType::CallTool:
        return capabilities.tools().has_value();
    case MethodType::ListPrompts:
    case MethodType::GetPrompt:
        return capabilities.prompts().has_value();
    case MethodType::ListResources:
    case MethodType::ResourceTemplates:
    case MethodType::ReadResource:
        return capabilities.resources().has_value();
    case MethodType::SubscribeResource:
    case MethodType::UnsubscribeResource:
        return capabilities.resources().has_value() && capabilities.resources()->subscribe().value_or(false);
    case MethodType::Complete:
        return capabilities.completions().has_value();
    case MethodType::SetLoggingLevel:
        return capabilities.logging().has_value();
    case MethodType::Unknown:
    case MethodType::Ping:
    case MethodType::Initialize:
    case MethodType::Discover:
    case MethodType::SubscriptionsListen:
    case MethodType::ServerRequest:
    case MethodType::ServerNotification:
    case MethodType::RawRequest:
    case MethodType::GetTask:
    case MethodType::UpdateTask:
    case MethodType::CancelTask:
        break;
    }
    return true;
}

bool McpProtocolClientProtocolManager::setServer(const McpServer &server)
{
    if (mClientStarted) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "We can't change server if client started.";
        return false;
    }
    mServer = server;
    return true;
}

qint64 McpProtocolClientProtocolManager::sendRawRequest(const QJsonObject &request)
{
    if (!mClient || !mClientStarted) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Client was not initialized";
        return -1;
    }
    if (request.value("method"_L1).toString().isEmpty()) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Raw request without method:" << request;
        return -1;
    }
    QJsonObject obj = request;
    if (!obj.contains("jsonrpc"_L1)) {
        obj.insert("jsonrpc"_L1, u"2.0"_s);
    }
    // Responses are matched with internal ids
    const qint64 identifier = requestId();
    obj.insert("id"_L1, identifier);
    return sendRequest(obj, identifier, MethodType::RawRequest);
}

qint64 McpProtocolClientProtocolManager::callTool(const QString &name, const QJsonObject &arguments)
{
    if (!mClient || !mInitialized) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Initialization not finished. Can't call tool" << name;
        return -1;
    }
    if (!serverSupports(MethodType::CallTool)) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Server doesn't support tools. Can't call tool" << name;
        return -1;
    }
    if (name.isEmpty()) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Tool name is empty";
        return -1;
    }
    McpProtocolCallToolRequestParams params;
    params.setName(name);
    if (!arguments.isEmpty()) {
        QMap<QString, QJsonValue> map;
        for (auto it = arguments.constBegin(); it != arguments.constEnd(); ++it) {
            map.insert(it.key(), it.value());
        }
        params.setArguments(std::move(map));
    }
    const qint64 identifier = requestId();
    // Request id is used as progress token: progressReceived() is emitted with it
    McpProtocolCallToolRequestParams::Meta meta;
    meta.setProgressToken(McpProtocolUtils::ProgressToken(identifier));
    params.setMeta(std::move(meta));
    McpProtocolCallToolRequest request;
    request.setId(identifier);
    request.setParams(std::move(params));
    return sendRequest(McpProtocolCallToolRequest::toJson(request), identifier, MethodType::CallTool);
}

void McpProtocolClientProtocolManager::cancelRequest(qint64 requestId, const QString &reason)
{
    if (mTasks.contains(requestId)) {
        // Request continues as a task on server side: it's cancelled with tasks/cancel
        cancelTask(requestId);
        return;
    }
    if (mInputRounds.contains(requestId)) {
        // Server already answered (input_required): nothing to cancel on server side
        cancelInputRound(requestId);
        return;
    }
    // List request can be in progress with another page request
    const auto it = std::find_if(mPendingRequests.cbegin(), mPendingRequests.cend(), [requestId](const PendingRequest &pending) {
        return pending.originalId == requestId && !isTaskRequest(pending.type);
    });
    if (it == mPendingRequests.cend()) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Request not found:" << requestId;
        return;
    }
    if (it->type == MethodType::Initialize || it->type == MethodType::Discover || it->type == MethodType::SubscriptionsListen) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Initialize request can't be cancelled";
        return;
    }
    // Response received later will be ignored
    const qint64 identifier = it.key();
    mPendingRequests.erase(it);
    sendCancelledNotification(identifier, reason);
}

void McpProtocolClientProtocolManager::sendCancelledNotification(qint64 identifier, const QString &reason)
{
    // Protocol 2026-07-28 over HTTP: no session, request is cancelled by closing its stream
    if (mStateless && mClient->cancelRequest(QJsonValue(identifier))) {
        return;
    }
    McpProtocolCancelledNotificationParams params;
    params.setRequestId(McpProtocolUtils::RequestId(identifier));
    if (!reason.isEmpty()) {
        params.setReason(reason);
    }
    McpProtocolCancelledNotification notification;
    notification.setParams(std::move(params));
    mClient->notify(McpProtocolCancelledNotification::toJson(notification));
}

std::chrono::milliseconds McpProtocolClientProtocolManager::requestTimeout() const
{
    return mRequestTimeout;
}

void McpProtocolClientProtocolManager::setRequestTimeout(std::chrono::milliseconds timeout)
{
    mRequestTimeout = timeout;
}

QString McpProtocolClientProtocolManager::clientName() const
{
    return mClientName;
}

void McpProtocolClientProtocolManager::setClientName(const QString &newClientName)
{
    mClientName = newClientName;
}

void McpProtocolClientProtocolManager::stopClient()
{
    if (!mClient || !mClientStarted) {
        return;
    }
    // State is reset in slotFinished
    mClient->stop();
}

bool McpProtocolClientProtocolManager::isInitialized() const
{
    return mInitialized;
}

bool McpProtocolClientProtocolManager::isStateless() const
{
    return mStateless;
}

McpProtocolInitializeResult McpProtocolClientProtocolManager::initializeResult() const
{
    return mInitializeResult;
}

std::optional<McpProtocolDiscoverResult> McpProtocolClientProtocolManager::discoverResult() const
{
    return mDiscoverResult;
}

void McpProtocolClientProtocolManager::initializeClient()
{
    if (mClientStarted) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Client already initialized";
        return;
    }
    if (!mServer.isValid()) {
        // Don't create a client which can't start
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Invalid server:" << mServer;
        Q_EMIT error(i18n("Invalid server settings."));
        return;
    }
    if (!mClient) {
        mClient = new TextAutoGenerateTextMcpProtocolCore::McpProtocolClient(mServer.transportType(), this);
        connect(mClient, &TextAutoGenerateTextMcpProtocolCore::McpProtocolClient::error, this, [this](const QString &strError) {
            qCDebug(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << " ERROR " << strError;
            if (mDiscovering) {
                // Older server can reject "server/discover" with an HTTP error: initialize is used instead
                qCDebug(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Ignore error during server/discover:" << strError;
                return;
            }
            Q_EMIT error(strError);
        });
        connect(mClient, &TextAutoGenerateTextMcpProtocolCore::McpProtocolClient::received, this, &McpProtocolClientProtocolManager::slotReceived);
        connect(mClient, &TextAutoGenerateTextMcpProtocolCore::McpProtocolClient::finished, this, &McpProtocolClientProtocolManager::slotFinished);
        connect(mClient, &TextAutoGenerateTextMcpProtocolCore::McpProtocolClient::started, this, [this]() {
            qCDebug(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << " Started ! ";
            if (McpProtocolUtils::isInitializeProtocolVersion(mProtocolVersion)) {
                // Older protocol requested: no "server/discover" probe
                initialize();
            } else {
                discover();
            }
            Q_EMIT started();
        });
    }
    mClient->setSettings(mServer.settings());
    if (!mClient->canStart()) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Impossible to start client:" << mServer;
        Q_EMIT error(i18n("Impossible to start client."));
        return;
    }
    mClientStarted = true;
    mClient->start();
}

void McpProtocolClientProtocolManager::slotFinished()
{
    qCDebug(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << " Finished ! ";
    mClientStarted = false;
    mInitialized = false;
    mInitializeResult = {};
    mDiscoverResult.reset();
    mDiscovering = false;
    mStateless = false;
    mLogLevel.reset();
    mListenRequestId = -1;
    mResourceSubscriptions.clear();
    mPendingSubscriptionChanges.clear();
    mInputRounds.clear();
    mInputUserRequests.clear();
    mTasks.clear();
    mPendingRequests.clear();
    mPendingUserRequests.clear();
    mTimeoutTimer->stop();
    Q_EMIT finished();
}

void McpProtocolClientProtocolManager::slotReceived(const QJsonObject &message)
{
    qCDebug(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << " receive " << message;
    logReceivedMessage(message);
    QJsonObject obj = message;
    MethodType type = MethodType::Unknown;
    if (obj.contains("method"_L1)) {
        type = obj.contains("id"_L1) ? MethodType::ServerRequest : MethodType::ServerNotification;
        if (type == MethodType::ServerRequest) {
            answerServerRequest(obj);
        }
    } else if (obj.contains("result"_L1) || obj.contains("error"_L1)) {
        const McpProtocolUtils::RequestId id = McpProtocolUtils::requestIdFromJson(obj.value("id"_L1));
        const qint64 *identifier = std::get_if<qint64>(&id);
        if (identifier && mPendingRequests.contains(*identifier)) {
            PendingRequest pending = mPendingRequests.take(*identifier);
            type = pending.type;
            if (type == MethodType::Discover) {
                // Internal probe: not forwarded with received()
                discoverResponseReceived(obj);
                return;
            } else if (type == MethodType::SubscriptionsListen) {
                // Internal request: not forwarded with received()
                listenResponseReceived(obj, pending);
                return;
            } else if (isTaskRequest(type)) {
                // Internal request: not forwarded with received()
                taskResponseReceived(obj, pending);
                return;
            } else if (type == MethodType::Initialize) {
                initializeResponseReceived(obj);
            } else if (isTaskResult(obj, type)) {
                // Request continues as a task: received() is emitted when it ends
                taskCreated(obj, std::move(pending));
                return;
            } else if (isInputRequired(obj, type)) {
                // Request is sent again when user answered
                inputRequiredReceived(obj, std::move(pending));
                return;
            } else if (!listKey(type).isEmpty()) {
                if (!processPaginatedResponse(obj, pending)) {
                    // Next page requested
                    return;
                }
            } else if (pending.originalId != *identifier) {
                // Request was sent again with input answers: caller only knows first request id
                obj["id"_L1] = pending.originalId;
            }
        } else {
            qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Response received for an unknown request id:" << obj.value("id"_L1);
        }
    } else {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Invalid message received:" << obj;
    }
    Q_EMIT received(obj, type);
    if (type == MethodType::ServerNotification) {
        serverNotificationReceived(obj);
    }
}

void McpProtocolClientProtocolManager::logReceivedMessage(const QJsonObject &message)
{
    MessageInfo info;
    info.message = message;
    info.dateTime = QDateTime::currentDateTime();
    info.direction = MessageDirection::Received;
    const McpProtocolUtils::RequestId id = McpProtocolUtils::requestIdFromJson(message.value("id"_L1));
    if (const qint64 *identifier = std::get_if<qint64>(&id); identifier && message.contains("id"_L1)) {
        info.identifier = *identifier;
    }
    if (message.contains("method"_L1)) {
        info.type = message.contains("id"_L1) ? MethodType::ServerRequest : MethodType::ServerNotification;
    } else if (const auto it = mPendingRequests.constFind(info.identifier); it != mPendingRequests.cend()) {
        info.type = it->type;
        info.elapsedMs = it->elapsed.elapsed();
    }
    Q_EMIT messageLogged(info);
}

void McpProtocolClientProtocolManager::serverNotificationReceived(const QJsonObject &obj)
{
    const QString method = obj.value("method"_L1).toString();
    if (method == QLatin1StringView(McpProtocolToolListChangedNotification::type())) {
        Q_EMIT toolsListChanged();
    } else if (method == QLatin1StringView(McpProtocolPromptListChangedNotification::type())) {
        Q_EMIT promptsListChanged();
    } else if (method == QLatin1StringView(McpProtocolResourceListChangedNotification::type())) {
        Q_EMIT resourcesListChanged();
    } else if (method == QLatin1StringView(McpProtocolCancelledNotification::type())) {
        // Server doesn't wait anymore for user answer (elicitation, sampling)
        const auto requestId = McpProtocolCancelledNotification::fromJson(obj).params().requestId();
        if (requestId.has_value() && mPendingUserRequests.contains(*requestId) && takePendingUserRequest(*requestId)) {
            Q_EMIT userRequestCancelled(*requestId);
        }
    } else if (method == QLatin1StringView(McpProtocolElicitationCompleteNotification::type())) {
        if (mUrlElicitationSupported) {
            const McpProtocolElicitationCompleteNotification notification = McpProtocolElicitationCompleteNotification::fromJson(obj);
            if (const QString elicitationId = notification.params().elicitationId(); !elicitationId.isEmpty()) {
                Q_EMIT elicitationCompleted(elicitationId);
            }
        }
    } else if (method == QLatin1StringView(McpProtocolResourceUpdatedNotification::type())) {
        if (const QString uri = McpProtocolResourceUpdatedNotification::fromJson(obj).params().uri(); !uri.isEmpty()) {
            Q_EMIT resourceUpdated(uri);
        }
    } else if (method == QLatin1StringView(McpProtocolLoggingMessageNotification::type())) {
        Q_EMIT loggingMessageReceived(McpProtocolLoggingMessageNotification::fromJson(obj).params());
    } else if (method == QLatin1StringView(McpProtocolProgressNotification::type())) {
        progressNotificationReceived(obj);
    } else if (method == QLatin1StringView(McpProtocolSubscriptionsAcknowledgedNotification::type())) {
        subscriptionsAcknowledged(obj);
    } else if (method == taskNotificationMethod) {
        taskNotificationReceived(obj);
    } else {
        qDebug() << "obj received not emitted" << obj;
    }
}

void McpProtocolClientProtocolManager::progressNotificationReceived(const QJsonObject &obj)
{
    const McpProtocolProgressNotificationParams params = McpProtocolProgressNotification::fromJson(obj).params();
    // We only send request ids as progress token
    const McpProtocolUtils::ProgressToken progressToken = params.progressToken();
    const qint64 *token = std::get_if<qint64>(&progressToken);
    const auto it = token ? mPendingRequests.find(*token) : mPendingRequests.end();
    if (it == mPendingRequests.end()) {
        qCDebug(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Progress received for an unknown token:" << progressToken;
        return;
    }
    // Server is still working on this request: don't let it time out
    it->deadline = QDeadlineTimer(mRequestTimeout);
    Q_EMIT progressReceived(it->originalId, params);
}

QString McpProtocolClientProtocolManager::listKey(MethodType type)
{
    switch (type) {
    case MethodType::ListTools:
        return u"tools"_s;
    case MethodType::ListPrompts:
        return u"prompts"_s;
    case MethodType::ListResources:
        return u"resources"_s;
    case MethodType::ResourceTemplates:
        return u"resourceTemplates"_s;
    case MethodType::GetPrompt:
    case MethodType::ReadResource:
    case MethodType::SubscribeResource:
    case MethodType::UnsubscribeResource:
    case MethodType::Complete:
    case MethodType::SetLoggingLevel:
    case MethodType::Unknown:
    case MethodType::Ping:
    case MethodType::Initialize:
    case MethodType::Discover:
    case MethodType::SubscriptionsListen:
    case MethodType::ServerRequest:
    case MethodType::ServerNotification:
    case MethodType::CallTool:
    case MethodType::RawRequest:
    case MethodType::GetTask:
    case MethodType::UpdateTask:
    case MethodType::CancelTask:
        break;
    }
    return {};
}

bool McpProtocolClientProtocolManager::processPaginatedResponse(QJsonObject &obj, PendingRequest &pending)
{
    // Caller only knows first request id
    obj["id"_L1] = pending.originalId;
    if (!obj.contains("result"_L1)) {
        // Error
        return true;
    }
    QJsonObject result = obj.value("result"_L1).toObject();
    const QString key = listKey(pending.type);
    const QJsonArray page = result.value(key).toArray();
    for (const auto &item : page) {
        pending.items.append(item);
    }
    ++pending.pageCount;
    // Empty string is a valid opaque cursor: only absence of nextCursor means last page
    if (const QJsonValue nextCursorValue = result.value("nextCursor"_L1); nextCursorValue.isString()) {
        const QString nextCursor = nextCursorValue.toString();
        if (nextCursor == pending.cursor || pending.pageCount >= maxPages) {
            qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Stop pagination of" << pending.type << "after" << pending.pageCount << "pages";
        } else {
            pending.cursor = nextCursor;
            listRequest(pending.type, std::move(pending));
            return false;
        }
    }
    // All pages are received: return all items in one response
    result[key] = pending.items;
    result.remove("nextCursor"_L1);
    obj["result"_L1] = result;
    return true;
}

void McpProtocolClientProtocolManager::answerServerRequest(const QJsonObject &obj)
{
    const McpProtocolUtils::RequestId id = McpProtocolUtils::requestIdFromJson(obj.value("id"_L1));
    const QString method = obj.value("method"_L1).toString();
    if (method == QLatin1StringView(McpProtocolPingRequest::type())) {
        sendResult(id, {});
        return;
    }
    const bool elicitationSupported = mElicitationSupported || mUrlElicitationSupported;
    const bool isUserRequest = (elicitationSupported && method == QLatin1StringView(McpProtocolElicitRequest::type()))
        || (mSamplingSupported && method == QLatin1StringView(McpProtocolCreateMessageRequest::type()));
    if (isUserRequest && mPendingUserRequests.contains(id)) {
        // Same id twice: user answer can't be associated to a request
        sendError(id, -32600, u"Request id already used"_s); // JSON-RPC "Invalid Request"
        return;
    }
    if (mRootsSupported && method == QLatin1StringView(McpProtocolListRootsRequest::type())) {
        McpProtocolListRootsResult result;
        result.setRoots(mRoots);
        sendResult(id, McpProtocolListRootsResult::toJson(result));
        return;
    }
    if (elicitationSupported && method == QLatin1StringView(McpProtocolElicitRequest::type())) {
        // Specification: mode not declared in capabilities must be rejected with "Invalid params"
        const QJsonObject params = obj.value("params"_L1).toObject();
        if (!elicitationModeSupported(params)) {
            const QString mode = params.value("mode"_L1).toString();
            sendError(id, -32602, u"Unsupported elicitation mode: %1"_s.arg(mode)); // JSON-RPC "Invalid params"
            return;
        }
        const McpProtocolElicitRequest request = McpProtocolElicitRequest::fromJson(obj);
        if (request == McpProtocolElicitRequest()) {
            sendError(id, -32602, u"Invalid elicitation request"_s); // JSON-RPC "Invalid params"
            return;
        }
        mPendingUserRequests.append(id);
        if (!isSignalConnected(QMetaMethod::fromSignal(&McpProtocolClientProtocolManager::elicitationRequested))) {
            McpProtocolElicitResult elicitResult;
            elicitResult.setAction(McpProtocolElicitResult::Action::Decline);
            respondToElicitation(id, elicitResult);
            return;
        }
        Q_EMIT elicitationRequested(id, request);
        return;
    }
    if (mSamplingSupported && method == QLatin1StringView(McpProtocolCreateMessageRequest::type())) {
        mPendingUserRequests.append(id);
        if (!isSignalConnected(QMetaMethod::fromSignal(&McpProtocolClientProtocolManager::samplingRequested))) {
            rejectSampling(id);
            return;
        }
        const McpProtocolCreateMessageRequest request = McpProtocolCreateMessageRequest::fromJson(obj);
        Q_EMIT samplingRequested(id, request);
        return;
    }
    qCDebug(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Unsupported server request:" << method;
    sendError(id, -32601, u"Method not found: %1"_s.arg(method)); // JSON-RPC "Method not found"
}

void McpProtocolClientProtocolManager::initializeResponseReceived(const QJsonObject &obj)
{
    if (const QJsonValue resultValue = obj.value("result"_L1); resultValue.isObject()) {
        const McpProtocolInitializeResult result = McpProtocolInitializeResult::fromJson(resultValue.toObject());
        if (!McpProtocolUtils::isInitializeProtocolVersion(McpProtocolUtils::convertProtocolVersionFromString(result.protocolVersion()))) {
            qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Unsupported protocol version:" << result.protocolVersion();
            Q_EMIT error(i18n("Unsupported protocol version: %1", result.protocolVersion()));
            // Specification: client must disconnect
            mClient->stop();
            return;
        }
        mInitializeResult = result;
        mInitialized = true;
        sendInitializedNotification();
        Q_EMIT initialized();
    } else {
        const McpProtocolJSONRPCErrorResponse response = McpProtocolJSONRPCErrorResponse::fromJson(obj);
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Initialize failed:" << response.error().message();
        Q_EMIT error(response.error().message());
        // Client can't be used without initialization
        mClient->stop();
    }
}

void McpProtocolClientProtocolManager::sendInitializedNotification()
{
    const TextAutoGenerateTextMcpProtocolCore::McpProtocolInitializedNotification notification;
    mClient->notify(TextAutoGenerateTextMcpProtocolCore::McpProtocolInitializedNotification::toJson(notification));
}

McpProtocolClientCapabilities McpProtocolClientProtocolManager::clientCapabilities() const
{
    McpProtocolClientCapabilities capabilities;
    if (mElicitationSupported || mUrlElicitationSupported) {
        // Announce supported modes: "elicitation": { "form": {}, "url": {} }
        McpProtocolClientCapabilities::Elicitation elicitation;
        if (mElicitationSupported) {
            elicitation.setForm(QMap<QString, QJsonValue>());
        }
        if (mUrlElicitationSupported) {
            elicitation.setUrl(QMap<QString, QJsonValue>());
        }
        capabilities.setElicitation(std::move(elicitation));
    }
    if (mRootsSupported) {
        McpProtocolClientCapabilities::Roots roots;
        roots.setListChanged(true);
        capabilities.setRoots(roots);
    }
    if (mSamplingSupported) {
        // Announce "sampling": {}
        capabilities.setSampling(McpProtocolClientCapabilities::Sampling());
    }
    if (mTasksSupported) {
        // Announce "extensions": { "io.modelcontextprotocol/tasks": {} }
        capabilities.setExtensions(QMap<QString, QJsonObject>{{QString(McpProtocolUtils::tasksExtensionKey), QJsonObject()}});
    }
    return capabilities;
}

McpProtocolImplementation McpProtocolClientProtocolManager::clientInfo() const
{
    McpProtocolImplementation info;
    info.setName(mClientName.isEmpty() ? QCoreApplication::applicationName() : mClientName);
    info.setVersion(QStringLiteral(TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_VERSION_STRING));
    return info;
}

void McpProtocolClientProtocolManager::discover()
{
    // Probe server: 2026-07-28 servers answer, older servers return an error (or ignore it)
    McpProtocolRequestMeta meta;
    meta.setProtocolVersion(McpProtocolUtils::convertProtocolVersionToString(McpProtocolUtils::ProtocolVersion::V2026_07_28));
    meta.setClientCapabilities(clientCapabilities());
    meta.setClientInfo(clientInfo());
    McpProtocolRequestParams params;
    params.setMeta(std::move(meta));
    McpProtocolDiscoverRequest request;
    request.setParams(std::move(params));
    const qint64 identifier = requestId();
    request.setId(identifier);
    mDiscovering = true;
    sendRequest(McpProtocolDiscoverRequest::toJson(request), identifier, MethodType::Discover);
    // Don't wait too long for older servers which ignore the request
    if (const auto it = mPendingRequests.find(identifier); it != mPendingRequests.end()) {
        it->deadline = QDeadlineTimer(std::min(mRequestTimeout, discoverTimeout));
    }
}

void McpProtocolClientProtocolManager::discoverResponseReceived(const QJsonObject &obj)
{
    const QJsonValue resultValue = obj.value("result"_L1);
    if (!resultValue.isObject()) {
        qCDebug(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "server/discover not supported, use initialize:" << obj.value("error"_L1);
        discoverFailed();
        return;
    }
    const McpProtocolDiscoverResult result = McpProtocolDiscoverResult::fromJson(resultValue.toObject());
    if (result.supportedVersions().isEmpty()) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Invalid server/discover result, use initialize";
        discoverFailed();
        return;
    }
    mDiscovering = false;
    mDiscoverResult = result;
    const QStringList supportedVersions = result.supportedVersions();
    bool initializeSupported = false;
    bool statelessSupported = false;
    for (const QString &version : supportedVersions) {
        const McpProtocolUtils::ProtocolVersion protocolVersion = McpProtocolUtils::convertProtocolVersionFromString(version);
        if (McpProtocolUtils::isInitializeProtocolVersion(protocolVersion)) {
            initializeSupported = true;
        } else if (protocolVersion == McpProtocolUtils::ProtocolVersion::V2026_07_28) {
            statelessSupported = true;
        }
    }
    if (statelessSupported) {
        startStateless();
        return;
    }
    if (!initializeSupported || mProtocolVersion == McpProtocolUtils::ProtocolVersion::V2026_07_28) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "No supported protocol version:" << supportedVersions;
        Q_EMIT error(i18n("Unsupported protocol version: %1", supportedVersions.join(u", "_s)));
        mClient->stop();
        return;
    }
    initialize();
}

void McpProtocolClientProtocolManager::startStateless()
{
    // Protocol 2026-07-28: no initialize, server capabilities come from server/discover
    qCDebug(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Use stateless protocol";
    mStateless = true;
    mInitialized = true;
    // List changes are only sent in stream of subscriptions/listen
    openListen();
    Q_EMIT initialized();
}

qint64 McpProtocolClientProtocolManager::statelessSubscriptionRequest(const QString &uri, MethodType type)
{
    // Protocol 2026-07-28 removed resources/subscribe: subscribed resources are a filter of subscriptions/listen
    if (type == MethodType::SubscribeResource) {
        if (!mResourceSubscriptions.contains(uri)) {
            mResourceSubscriptions.append(uri);
        }
    } else if (!mResourceSubscriptions.removeOne(uri)) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Resource is not subscribed:" << uri;
        return -1;
    }
    // Not sent: response is emitted when server acknowledged the new filter
    const qint64 identifier = requestId();
    mPendingSubscriptionChanges.append({identifier, type});
    openListen();
    return identifier;
}

void McpProtocolClientProtocolManager::openListen()
{
    // Filter can't be changed: open a new stream with the new filter
    closeListen();
    McpProtocolSubscriptionFilter filter;
    const McpProtocolServerCapabilities capabilities = mDiscoverResult.has_value() ? mDiscoverResult->capabilities() : McpProtocolServerCapabilities();
    if (capabilities.tools().has_value() && capabilities.tools()->listChanged().value_or(false)) {
        filter.setToolsListChanged(true);
    }
    if (capabilities.prompts().has_value() && capabilities.prompts()->listChanged().value_or(false)) {
        filter.setPromptsListChanged(true);
    }
    if (capabilities.resources().has_value() && capabilities.resources()->listChanged().value_or(false)) {
        filter.setResourcesListChanged(true);
    }
    if (!mResourceSubscriptions.isEmpty()) {
        filter.setResourceSubscriptions(mResourceSubscriptions);
    }
    if (filter == McpProtocolSubscriptionFilter()) {
        // Nothing to listen: last resource was unsubscribed. Answer when control returns to event loop.
        QTimer::singleShot(0, this, [this]() {
            if (mListenRequestId < 0) {
                finishSubscriptionChanges();
            }
        });
        return;
    }
    McpProtocolSubscriptionsListenRequestParams params;
    params.setNotifications(std::move(filter));
    McpProtocolSubscriptionsListenRequest request;
    const qint64 identifier = requestId();
    request.setId(identifier);
    request.setParams(std::move(params));
    mListenRequestId = identifier;
    sendRequest(McpProtocolSubscriptionsListenRequest::toJson(request), identifier, MethodType::SubscriptionsListen);
    // Stream stays open until server or client closes it
    if (const auto it = mPendingRequests.find(identifier); it != mPendingRequests.end()) {
        it->deadline = QDeadlineTimer(QDeadlineTimer::Forever);
    }
}

void McpProtocolClientProtocolManager::closeListen()
{
    if (mListenRequestId < 0) {
        return;
    }
    const qint64 identifier = std::exchange(mListenRequestId, -1);
    if (mPendingRequests.remove(identifier)) {
        sendCancelledNotification(identifier, {});
    }
}

void McpProtocolClientProtocolManager::listenResponseReceived(const QJsonObject &obj, const PendingRequest &pending)
{
    // Request is not pending anymore: it was the current one
    mListenRequestId = -1;
    if (const QJsonValue error = obj.value("error"_L1); !error.isUndefined()) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "subscriptions/listen failed:" << error;
        finishSubscriptionChanges(error);
        return;
    }
    // Server ended subscription (e.g. it's stopping): listen again
    finishSubscriptionChanges();
    if (pending.elapsed.elapsed() < minListenDurationMs) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "subscriptions/listen closed too soon by server, don't listen anymore";
        return;
    }
    openListen();
}

void McpProtocolClientProtocolManager::subscriptionsAcknowledged(const QJsonObject &obj)
{
    if (mListenRequestId < 0) {
        return;
    }
    // Acknowledgement of a previous (closed) stream must be ignored
    const QJsonValue subscriptionId = obj.value("params"_L1).toObject().value("_meta"_L1).toObject().value("io.modelcontextprotocol/subscriptionId"_L1);
    if (!subscriptionId.isUndefined() && subscriptionId.toInteger(-1) != mListenRequestId) {
        qCDebug(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Ignore acknowledgement of subscription" << subscriptionId;
        return;
    }
    finishSubscriptionChanges();
}

void McpProtocolClientProtocolManager::finishSubscriptionChanges(const std::optional<QJsonValue> &error)
{
    // A slot connected to received() can subscribe again
    const QList<std::pair<qint64, MethodType>> changes = std::exchange(mPendingSubscriptionChanges, {});
    for (const auto &[identifier, type] : changes) {
        QJsonObject response{{"jsonrpc"_L1, u"2.0"_s}, {"id"_L1, identifier}};
        if (error.has_value()) {
            response.insert("error"_L1, *error);
        } else {
            response.insert("result"_L1, QJsonObject());
        }
        Q_EMIT received(response, type);
    }
}

bool McpProtocolClientProtocolManager::elicitationModeSupported(const QJsonObject &params) const
{
    const QString mode = params.value("mode"_L1).toString(QString::fromLatin1(McpProtocolElicitRequestFormParams::mode()));
    const bool supported = (mode == QLatin1StringView(McpProtocolElicitRequestFormParams::mode()) && mElicitationSupported)
        || (mode == QLatin1StringView(McpProtocolElicitRequestURLParams::mode()) && mUrlElicitationSupported);
    if (!supported) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Unsupported elicitation mode:" << mode;
    }
    return supported;
}

bool McpProtocolClientProtocolManager::isInputRequired(const QJsonObject &obj, MethodType type)
{
    // Specification: only these requests can be answered with "input_required"
    if (type != MethodType::CallTool && type != MethodType::GetPrompt && type != MethodType::ReadResource) {
        return false;
    }
    const QJsonValue resultType = obj.value("result"_L1).toObject().value("resultType"_L1);
    return McpProtocolUtils::convertResultTypeFromString(resultType.toString()) == McpProtocolUtils::ResultType::InputRequired;
}

void McpProtocolClientProtocolManager::inputRequiredReceived(const QJsonObject &obj, PendingRequest pending)
{
    const qint64 originalId = pending.originalId;
    const MethodType type = pending.type;
    if (++pending.inputRounds > maxInputRounds) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Too many input_required results for request" << originalId;
        McpProtocolError mcpError;
        mcpError.setCode(-32603); // JSON-RPC "Internal error"
        mcpError.setMessage(i18n("Server asked for input too many times."));
        McpProtocolJSONRPCErrorResponse response;
        response.setId(McpProtocolUtils::RequestId(originalId));
        response.setError(std::move(mcpError));
        Q_EMIT received(McpProtocolJSONRPCErrorResponse::toJson(response), type);
        return;
    }
    const QJsonObject result = obj.value("result"_L1).toObject();
    const QJsonObject inputRequests = result.value("inputRequests"_L1).toObject();
    InputRound round;
    round.pending = std::move(pending);
    if (const QJsonValue requestState = result.value("requestState"_L1); requestState.isString()) {
        round.requestState = requestState.toString();
    }
    // All inputs are counted first: an input answered synchronously must not send request too soon
    round.remaining = inputRequests.count();
    if (round.remaining == 0) {
        // Only "requestState": request can be sent again immediately
        retryWithInputs(round);
        return;
    }
    mInputRounds.insert(originalId, std::move(round));
    for (auto it = inputRequests.constBegin(); it != inputRequests.constEnd(); ++it) {
        handleInputRequest(originalId, it.key(), it.value().toObject());
    }
}

void McpProtocolClientProtocolManager::handleInputRequest(qint64 originalId, const QString &key, const QJsonObject &inputRequest)
{
    if (!mInputRounds.contains(originalId)) {
        // Request was cancelled by a slot
        return;
    }
    const QString method = inputRequest.value("method"_L1).toString();
    const QJsonObject params = inputRequest.value("params"_L1).toObject();
    if (mRootsSupported && method == QLatin1StringView(McpProtocolListRootsRequest::type())) {
        McpProtocolListRootsResult result;
        result.setRoots(mRoots);
        setInputResponse(originalId, key, McpProtocolListRootsResult::toJson(result));
        return;
    }
    // Answered later by user: an unique id is used for elicitationRequested()/samplingRequested()
    const QString userRequestKey = u"input-%1-%2"_s.arg(originalId).arg(key);
    const McpProtocolUtils::RequestId userRequestId(userRequestKey);
    // Input request has no id: same JSON-RPC request as a server request, with id given to user
    QJsonObject message = inputRequest;
    message["jsonrpc"_L1] = u"2.0"_s;
    message["id"_L1] = userRequestKey;
    if ((mElicitationSupported || mUrlElicitationSupported) && method == QLatin1StringView(McpProtocolElicitRequest::type())
        && elicitationModeSupported(params)) {
        const McpProtocolElicitRequest request = McpProtocolElicitRequest::fromJson(message);
        if (request != McpProtocolElicitRequest()) {
            mPendingUserRequests.append(userRequestId);
            mInputUserRequests.insert(userRequestKey, {originalId, key});
            if (!isSignalConnected(QMetaMethod::fromSignal(&McpProtocolClientProtocolManager::elicitationRequested))) {
                McpProtocolElicitResult elicitResult;
                elicitResult.setAction(McpProtocolElicitResult::Action::Decline);
                respondToElicitation(userRequestId, elicitResult);
                return;
            }
            Q_EMIT elicitationRequested(userRequestId, request);
            return;
        }
    } else if (mSamplingSupported && method == QLatin1StringView(McpProtocolCreateMessageRequest::type())) {
        mPendingUserRequests.append(userRequestId);
        mInputUserRequests.insert(userRequestKey, {originalId, key});
        if (!isSignalConnected(QMetaMethod::fromSignal(&McpProtocolClientProtocolManager::samplingRequested))) {
            rejectSampling(userRequestId);
            return;
        }
        Q_EMIT samplingRequested(userRequestId, McpProtocolCreateMessageRequest::fromJson(message));
        return;
    }
    // Server must only ask what we announced: input is not answered
    qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Unsupported input request:" << method;
    setInputResponse(originalId, key, std::nullopt);
}

bool McpProtocolClientProtocolManager::answerInputRequest(const McpProtocolUtils::RequestId &id, const std::optional<QJsonObject> &response)
{
    const QString *key = std::get_if<QString>(&id);
    if (!key) {
        return false;
    }
    const auto it = mInputUserRequests.constFind(*key);
    if (it == mInputUserRequests.cend()) {
        return false;
    }
    const auto [originalId, inputKey] = *it;
    mInputUserRequests.erase(it);
    setInputResponse(originalId, inputKey, response);
    return true;
}

void McpProtocolClientProtocolManager::setInputResponse(qint64 originalId, const QString &key, const std::optional<QJsonObject> &response)
{
    const auto it = mInputRounds.find(originalId);
    if (it == mInputRounds.end()) {
        return;
    }
    if (response.has_value()) {
        it->responses.insert(key, *response);
    }
    if (--it->remaining > 0) {
        return;
    }
    const InputRound round = mInputRounds.take(originalId);
    if (mTasks.contains(originalId)) {
        // Tasks extension: answers are sent with tasks/update, task continues
        sendTaskUpdate(originalId, round.responses);
        return;
    }
    retryWithInputs(round);
}

void McpProtocolClientProtocolManager::retryWithInputs(const InputRound &round)
{
    // Specification: retry is a new request with another id
    QJsonObject request = round.pending.request;
    const qint64 identifier = requestId();
    request["id"_L1] = identifier;
    QJsonObject params = request.value("params"_L1).toObject();
    params.remove("inputResponses"_L1);
    params.remove("requestState"_L1);
    if (!round.responses.isEmpty()) {
        params["inputResponses"_L1] = round.responses;
    }
    if (round.requestState.has_value()) {
        params["requestState"_L1] = *round.requestState;
    }
    // Progress token is the request id: progress of new request must be found
    if (QJsonObject meta = params.value("_meta"_L1).toObject(); meta.contains("progressToken"_L1)) {
        meta["progressToken"_L1] = identifier;
        params["_meta"_L1] = meta;
    }
    request["params"_L1] = params;
    sendRequest(request, identifier, round.pending.type, round.pending);
}

void McpProtocolClientProtocolManager::cancelInputRound(qint64 originalId)
{
    mInputRounds.remove(originalId);
    // User doesn't need to answer anymore
    for (auto it = mInputUserRequests.begin(); it != mInputUserRequests.end();) {
        if (it->first != originalId) {
            ++it;
            continue;
        }
        const McpProtocolUtils::RequestId id(it.key());
        it = mInputUserRequests.erase(it);
        if (takePendingUserRequest(id)) {
            Q_EMIT userRequestCancelled(id);
        }
    }
}

bool McpProtocolClientProtocolManager::isTaskRequest(MethodType type)
{
    return type == MethodType::GetTask || type == MethodType::UpdateTask || type == MethodType::CancelTask;
}

bool McpProtocolClientProtocolManager::isTaskResult(const QJsonObject &obj, MethodType type) const
{
    // Server must not create a task when client didn't announce the extension
    if (!mTasksSupported || (type != MethodType::CallTool && type != MethodType::GetPrompt && type != MethodType::ReadResource)) {
        return false;
    }
    const QJsonValue resultType = obj.value("result"_L1).toObject().value("resultType"_L1);
    return resultType.isString() && McpProtocolUtils::convertResultTypeFromString(resultType.toString()) == McpProtocolUtils::ResultType::Task;
}

void McpProtocolClientProtocolManager::taskCreated(const QJsonObject &obj, PendingRequest pending)
{
    const qint64 originalId = pending.originalId;
    // CreateTaskResult: task fields are at top level of result
    const McpProtocolDetailedTask task = McpProtocolDetailedTask::fromJson(obj.value("result"_L1).toObject());
    if (!task.isValid()) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Invalid task created for request" << originalId;
        Q_EMIT received(errorResponse(originalId, makeError(internalErrorCode, i18n("Invalid task result."))), pending.type);
        return;
    }
    qCDebug(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Request" << originalId << "continues as task" << task.taskId();
    TaskInfo info;
    info.pending = std::move(pending);
    info.taskId = task.taskId();
    info.elapsed.start();
    mTasks.insert(originalId, std::move(info));
    taskUpdated(originalId, task);
}

void McpProtocolClientProtocolManager::taskUpdated(qint64 originalId, const McpProtocolDetailedTask &task)
{
    auto it = mTasks.find(originalId);
    if (it == mTasks.end()) {
        return;
    }
    if (task.taskId() != it->taskId) {
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Unexpected task id" << task.taskId() << "for task" << it->taskId;
        return;
    }
    // Server can change poll interval and ttl at any time
    if (task.pollIntervalMs().has_value()) {
        it->pollIntervalMs = task.pollIntervalMs();
    }
    it->ttlMs = task.ttlMs();
    const bool changed = it->status != task.status() || it->statusMessage != task.statusMessage();
    it->status = task.status();
    it->statusMessage = task.statusMessage();
    if (changed) {
        Q_EMIT taskStatusChanged(originalId, task);
        // A slot can cancel request
        if (!mTasks.contains(originalId)) {
            return;
        }
    }
    switch (task.status()) {
    case McpProtocolUtils::TaskStatus::Completed:
        if (const std::optional<QJsonObject> result = task.result(); result.has_value()) {
            // Final result of the request, with the id known by caller
            finishTask(originalId, QJsonObject{{"jsonrpc"_L1, u"2.0"_s}, {"id"_L1, originalId}, {"result"_L1, *result}});
        } else {
            // CreateTaskResult doesn't contain result: it's returned by tasks/get
            taskRequestFailed(originalId, MethodType::GetTask, makeError(internalErrorCode, i18n("Task completed without result.")));
        }
        return;
    case McpProtocolUtils::TaskStatus::Failed:
        failTask(originalId, task.error().value_or(makeError(internalErrorCode, task.statusMessage().value_or(i18n("Task failed.")))));
        return;
    case McpProtocolUtils::TaskStatus::Cancelled:
        failTask(originalId, makeError(internalErrorCode, task.statusMessage().value_or(i18n("Task was cancelled."))));
        return;
    case McpProtocolUtils::TaskStatus::InputRequired:
        handleTaskInputRequests(originalId, task.inputRequests().value_or(QJsonObject()));
        return;
    case McpProtocolUtils::TaskStatus::Working:
    case McpProtocolUtils::TaskStatus::Unknown:
        scheduleTaskPoll(originalId);
        return;
    }
}

void McpProtocolClientProtocolManager::handleTaskInputRequests(qint64 originalId, const QJsonObject &inputRequests)
{
    const auto it = mTasks.find(originalId);
    if (it == mTasks.end()) {
        return;
    }
    if (mInputRounds.contains(originalId)) {
        // User is answering previous input requests: new ones are received after tasks/update
        return;
    }
    // Same input requests are returned until they are answered
    QJsonObject newInputRequests;
    for (auto inputIt = inputRequests.constBegin(); inputIt != inputRequests.constEnd(); ++inputIt) {
        if (!it->handledInputKeys.contains(inputIt.key())) {
            it->handledInputKeys.insert(inputIt.key());
            newInputRequests.insert(inputIt.key(), inputIt.value());
        }
    }
    if (newInputRequests.isEmpty()) {
        // Server didn't take answers into account yet
        scheduleTaskPoll(originalId);
        return;
    }
    InputRound round;
    round.pending = it->pending;
    // All inputs are counted first: an input answered synchronously must not send answers too soon
    round.remaining = newInputRequests.count();
    mInputRounds.insert(originalId, std::move(round));
    for (auto inputIt = newInputRequests.constBegin(); inputIt != newInputRequests.constEnd(); ++inputIt) {
        handleInputRequest(originalId, inputIt.key(), inputIt.value().toObject());
    }
}

void McpProtocolClientProtocolManager::scheduleTaskPoll(qint64 originalId)
{
    const auto it = mTasks.find(originalId);
    if (it == mTasks.end()) {
        return;
    }
    const qint64 interval = std::max(minTaskPollIntervalMs, it->pollIntervalMs.value_or(defaultTaskPollInterval.count()));
    // Previous scheduled poll is ignored
    const quint64 generation = ++it->pollGeneration;
    QTimer::singleShot(std::chrono::milliseconds(interval), this, [this, originalId, generation]() {
        if (const auto it = mTasks.constFind(originalId); it != mTasks.cend() && it->pollGeneration == generation) {
            pollTask(originalId);
        }
    });
}

void McpProtocolClientProtocolManager::pollTask(qint64 originalId)
{
    const auto it = mTasks.find(originalId);
    if (it == mTasks.end() || it->requestInProgress) {
        return;
    }
    if (it->ttlMs.has_value() && it->elapsed.elapsed() > *it->ttlMs) {
        // Specification: task can be considered unusable after its ttl
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Task expired:" << it->taskId;
        abortTask(originalId, makeError(internalErrorCode, i18n("Task expired.")));
        return;
    }
    McpProtocolGetTaskRequest::Params params;
    params.setTaskId(it->taskId);
    McpProtocolGetTaskRequest request;
    const qint64 identifier = requestId();
    request.setId(identifier);
    request.setParams(std::move(params));
    it->requestInProgress = true;
    PendingRequest pending;
    pending.originalId = originalId;
    sendRequest(McpProtocolGetTaskRequest::toJson(request), identifier, MethodType::GetTask, std::move(pending));
}

void McpProtocolClientProtocolManager::sendTaskUpdate(qint64 originalId, const QJsonObject &inputResponses)
{
    const auto it = mTasks.find(originalId);
    if (it == mTasks.end()) {
        return;
    }
    if (inputResponses.isEmpty()) {
        // Nothing can be answered (unsupported or rejected requests): task would wait forever
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "No answer for input requests of task" << it->taskId;
        abortTask(originalId, makeError(internalErrorCode, i18n("Input requested by server was not provided.")));
        return;
    }
    McpProtocolUpdateTaskRequest::Params params;
    params.setTaskId(it->taskId);
    params.setInputResponses(inputResponses);
    McpProtocolUpdateTaskRequest request;
    const qint64 identifier = requestId();
    request.setId(identifier);
    request.setParams(std::move(params));
    it->requestInProgress = true;
    PendingRequest pending;
    pending.originalId = originalId;
    sendRequest(McpProtocolUpdateTaskRequest::toJson(request), identifier, MethodType::UpdateTask, std::move(pending));
}

void McpProtocolClientProtocolManager::taskResponseReceived(const QJsonObject &obj, const PendingRequest &pending)
{
    const qint64 originalId = pending.originalId;
    const QJsonValue errorValue = obj.value("error"_L1);
    if (pending.type == MethodType::CancelTask) {
        // Task is already removed: server informs only if it can't cancel it
        if (errorValue.isObject()) {
            qCDebug(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "tasks/cancel failed:" << errorValue;
        }
        return;
    }
    const auto it = mTasks.find(originalId);
    if (it == mTasks.end()) {
        // Task ended meanwhile (notification)
        return;
    }
    it->requestInProgress = false;
    if (errorValue.isObject()) {
        taskRequestFailed(originalId, pending.type, McpProtocolError::fromJson(errorValue.toObject()));
        return;
    }
    if (pending.type == MethodType::UpdateTask) {
        // Answers acknowledged: next poll returns the new state
        scheduleTaskPoll(originalId);
        return;
    }
    // GetTaskResult: task fields are at top level of result
    const McpProtocolDetailedTask task = McpProtocolDetailedTask::fromJson(obj.value("result"_L1).toObject());
    if (!task.isValid()) {
        taskRequestFailed(originalId, pending.type, makeError(internalErrorCode, i18n("Invalid task result.")));
        return;
    }
    it->pollFailures = 0;
    taskUpdated(originalId, task);
}

void McpProtocolClientProtocolManager::taskRequestFailed(qint64 originalId, MethodType requestType, const McpProtocolError &error)
{
    const auto it = mTasks.find(originalId);
    if (requestType == MethodType::CancelTask || it == mTasks.end()) {
        return;
    }
    it->requestInProgress = false;
    qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << requestType << "failed for task" << it->taskId << error.message();
    if (requestType == MethodType::UpdateTask) {
        // Answers are lost: server would wait for them forever
        abortTask(originalId, error);
        return;
    }
    const int code = error.code();
    if (code == invalidParamsErrorCode || code == methodNotFoundErrorCode || code == missingRequiredClientCapabilityErrorCode) {
        // Task doesn't exist anymore (expired…) or server can't answer: polling again doesn't help
        failTask(originalId, error);
        return;
    }
    if (++it->pollFailures >= maxTaskPollFailures) {
        failTask(originalId, error);
        return;
    }
    scheduleTaskPoll(originalId);
}

void McpProtocolClientProtocolManager::taskNotificationReceived(const QJsonObject &obj)
{
    // Params contain the whole task: same as a tasks/get result
    const McpProtocolDetailedTask task = McpProtocolDetailedTask::fromJson(obj.value("params"_L1).toObject());
    if (!task.isValid()) {
        return;
    }
    const auto it = std::find_if(mTasks.cbegin(), mTasks.cend(), [&task](const TaskInfo &info) {
        return info.taskId == task.taskId();
    });
    if (it == mTasks.cend()) {
        qCDebug(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Notification received for an unknown task:" << task.taskId();
        return;
    }
    taskUpdated(it.key(), task);
}

std::optional<McpProtocolClientProtocolManager::TaskInfo> McpProtocolClientProtocolManager::removeTask(qint64 originalId)
{
    const auto it = mTasks.find(originalId);
    if (it == mTasks.end()) {
        return std::nullopt;
    }
    TaskInfo info = std::move(*it);
    mTasks.erase(it);
    // Responses of tasks/get or tasks/update in progress are ignored
    for (auto pendingIt = mPendingRequests.begin(); pendingIt != mPendingRequests.end();) {
        if (pendingIt->originalId == originalId && isTaskRequest(pendingIt->type)) {
            pendingIt = mPendingRequests.erase(pendingIt);
        } else {
            ++pendingIt;
        }
    }
    // User doesn't need to answer input requests anymore
    if (mInputRounds.contains(originalId)) {
        cancelInputRound(originalId);
    }
    return info;
}

void McpProtocolClientProtocolManager::finishTask(qint64 originalId, const QJsonObject &response)
{
    if (const std::optional<TaskInfo> info = removeTask(originalId); info.has_value()) {
        Q_EMIT received(response, info->pending.type);
    }
}

void McpProtocolClientProtocolManager::failTask(qint64 originalId, const McpProtocolError &error)
{
    finishTask(originalId, errorResponse(originalId, error));
}

void McpProtocolClientProtocolManager::abortTask(qint64 originalId, const McpProtocolError &error)
{
    const auto it = mTasks.constFind(originalId);
    if (it == mTasks.cend()) {
        return;
    }
    const MethodType type = it->pending.type;
    cancelTask(originalId);
    Q_EMIT received(errorResponse(originalId, error), type);
}

void McpProtocolClientProtocolManager::cancelTask(qint64 originalId)
{
    const std::optional<TaskInfo> info = removeTask(originalId);
    if (!info.has_value()) {
        return;
    }
    // Specification: tasks are cancelled with tasks/cancel, not with notifications/cancelled
    McpProtocolCancelTaskRequest::Params params;
    params.setTaskId(info->taskId);
    McpProtocolCancelTaskRequest request;
    const qint64 identifier = requestId();
    request.setId(identifier);
    request.setParams(std::move(params));
    PendingRequest pending;
    pending.originalId = originalId;
    sendRequest(McpProtocolCancelTaskRequest::toJson(request), identifier, MethodType::CancelTask, std::move(pending));
}

QJsonObject McpProtocolClientProtocolManager::addStatelessMeta(const QJsonObject &request) const
{
    // Each stateless request carries protocol version, client capabilities and client info.
    // Values already set by caller (raw request) are kept.
    QJsonObject params = request.value("params"_L1).toObject();
    McpProtocolRequestMeta meta = McpProtocolRequestMeta::fromJson(params.value("_meta"_L1).toObject());
    if (!meta.protocolVersion().has_value()) {
        meta.setProtocolVersion(McpProtocolUtils::convertProtocolVersionToString(McpProtocolUtils::ProtocolVersion::V2026_07_28));
    }
    if (!meta.clientCapabilities().has_value()) {
        meta.setClientCapabilities(clientCapabilities());
    }
    if (!meta.clientInfo().has_value()) {
        meta.setClientInfo(clientInfo());
    }
    if (!meta.logLevel().has_value()) {
        meta.setLogLevel(mLogLevel);
    }
    params["_meta"_L1] = McpProtocolRequestMeta::toJson(meta);
    QJsonObject obj = request;
    obj["params"_L1] = params;
    return obj;
}

void McpProtocolClientProtocolManager::discoverFailed()
{
    mDiscoverResult.reset();
    // Transport can emit error() just after the error response (HTTP 400…): keep ignoring it,
    // initialize when control returns to the event loop.
    QTimer::singleShot(0, this, [this]() {
        if (!mDiscovering) {
            // Client stopped
            return;
        }
        mDiscovering = false;
        if (mProtocolVersion == McpProtocolUtils::ProtocolVersion::V2026_07_28) {
            // Stateless protocol requested: don't fall back to initialize
            qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Server doesn't support stateless protocol";
            Q_EMIT error(i18n("Server does not support protocol version %1.",
                              McpProtocolUtils::convertProtocolVersionToString(McpProtocolUtils::ProtocolVersion::V2026_07_28)));
            mClient->stop();
            return;
        }
        initialize();
    });
}

void McpProtocolClientProtocolManager::initialize()
{
    TextAutoGenerateTextMcpProtocolCore::McpProtocolInitializeRequest initRequest;
    TextAutoGenerateTextMcpProtocolCore::McpProtocolInitializeRequestParams params;
    // Newest version negotiated with initialize, unless an older one is requested
    params.setProtocolVersion(McpProtocolUtils::convertProtocolVersionToString(
        McpProtocolUtils::isInitializeProtocolVersion(mProtocolVersion) ? mProtocolVersion : McpProtocolUtils::ProtocolVersion::V2025_11_25));

    params.setClientInfo(clientInfo());
    McpProtocolClientCapabilities capabilities = clientCapabilities();
    // Extensions (tasks…) are only negotiated with the stateless protocol (2026-07-28)
    capabilities.setExtensions(std::nullopt);
    params.setCapabilities(std::move(capabilities));

    initRequest.setParams(std::move(params));
    const qint64 identifier = requestId();
    initRequest.setId(identifier);
    qCDebug(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << " initRequest " << initRequest;
    sendRequest(TextAutoGenerateTextMcpProtocolCore::McpProtocolInitializeRequest::toJson(initRequest), identifier, MethodType::Initialize);
}

qint64 McpProtocolClientProtocolManager::ping()
{
    TextAutoGenerateTextMcpProtocolCore::McpProtocolPingRequest pingRequest;
    const qint64 identifier = requestId();
    pingRequest.setId(identifier);
    return sendRequest(TextAutoGenerateTextMcpProtocolCore::McpProtocolPingRequest::toJson(pingRequest), identifier, MethodType::Ping);
}

qint64 McpProtocolClientProtocolManager::listRequest(MethodType type)
{
    return listRequest(type, PendingRequest());
}

qint64 McpProtocolClientProtocolManager::listRequest(MethodType type, PendingRequest pending)
{
    std::optional<McpProtocolPaginatedRequestParams> params;
    if (pending.cursor.has_value()) {
        McpProtocolPaginatedRequestParams paginatedParams;
        paginatedParams.setCursor(pending.cursor);
        params = std::move(paginatedParams);
    }
    const qint64 identifier = requestId();
    QJsonObject request;
    switch (type) {
    case MethodType::ListTools: {
        McpProtocolListToolsRequest listToolsRequest;
        listToolsRequest.setId(identifier);
        listToolsRequest.setParams(std::move(params));
        request = McpProtocolListToolsRequest::toJson(listToolsRequest);
        break;
    }
    case MethodType::ListResources: {
        McpProtocolListResourcesRequest listResourcesRequest;
        listResourcesRequest.setId(identifier);
        listResourcesRequest.setParams(std::move(params));
        request = McpProtocolListResourcesRequest::toJson(listResourcesRequest);
        break;
    }
    case MethodType::ListPrompts: {
        McpProtocolListPromptsRequest listPromptsRequest;
        listPromptsRequest.setId(identifier);
        listPromptsRequest.setParams(std::move(params));
        request = McpProtocolListPromptsRequest::toJson(listPromptsRequest);
        break;
    }
    case MethodType::ResourceTemplates: {
        McpProtocolListResourceTemplatesRequest resourceTemplatesRequest;
        resourceTemplatesRequest.setId(identifier);
        resourceTemplatesRequest.setParams(std::move(params));
        request = McpProtocolListResourceTemplatesRequest::toJson(resourceTemplatesRequest);
        break;
    }
    default:
        qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "It's a bug:" << type << "is not a list request";
        return -1;
    }
    return sendRequest(request, identifier, type, std::move(pending));
}

#include "moc_mcpprotocolclientprotocolmanager.cpp"
