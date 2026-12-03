/*
  SPDX-FileCopyrightText: 2026 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once
#include "textautogeneratetextmcpprotocolcore_export.h"
#include <QJsonValue>
#include <QList>
#include <QMap>
#include <QString>
#include <QStringList>
#include <cstdint>
#include <optional>
#include <variant>
class QDebug;
class QJsonObject;
namespace TextAutoGenerateTextMcpProtocolCore
{
class McpProtocolTextResourceContents;
class McpProtocolBlobResourceContents;
class McpProtocolTextContent;
class McpProtocolImageContent;
class McpProtocolAudioContent;
class McpProtocolResourceLink;
class McpProtocolEmbeddedResource;
class McpProtocolToolUseContent;
class McpProtocolToolResultContent;
class McpProtocolPromptReference;
class McpProtocolResourceTemplateReference;
class McpProtocolInitializeRequest;
class McpProtocolPingRequest;
class McpProtocolListResourcesRequest;
class McpProtocolListResourceTemplatesRequest;
class McpProtocolReadResourceRequest;
class McpProtocolSubscribeRequest;
class McpProtocolUnsubscribeRequest;
class McpProtocolListPromptsRequest;
class McpProtocolGetPromptRequest;
class McpProtocolListToolsRequest;
class McpProtocolCallToolRequest;
class McpProtocolGetTaskRequest;
class McpProtocolGetTaskPayloadRequest;
class McpProtocolCancelTaskRequest;
class McpProtocolListTasksRequest;
class McpProtocolSetLevelRequest;
class McpProtocolCompleteRequest;
class McpProtocolDiscoverRequest;
class McpProtocolSubscriptionsListenRequest;

class McpProtocolCancelledNotification;
class McpProtocolInitializedNotification;
class McpProtocolProgressNotification;
class McpProtocolTaskStatusNotification;
class McpProtocolRootsListChangedNotification;

class McpProtocolResourceListChangedNotification;
class McpProtocolResourceUpdatedNotification;
class McpProtocolPromptListChangedNotification;
class McpProtocolToolListChangedNotification;
class McpProtocolLoggingMessageNotification;
class McpProtocolElicitationCompleteNotification;
class McpProtocolSubscriptionsAcknowledgedNotification;

class McpProtocolResult;
class McpProtocolInitializeResult;
class McpProtocolListResourcesResult;
class McpProtocolListResourceTemplatesResult;
class McpProtocolReadResourceResult;
class McpProtocolListPromptsResult;
class McpProtocolGetPromptResult;
class McpProtocolListToolsResult;
class McpProtocolCallToolResult;
class McpProtocolGetTaskResult;
class McpProtocolGetTaskPayloadResult;
class McpProtocolCancelTaskResult;
class McpProtocolListTasksResult;
class McpProtocolCompleteResult;
class McpProtocolDiscoverResult;
class McpProtocolSubscriptionsListenResult;
class McpProtocolCreateMessageRequest;
class McpProtocolListRootsRequest;
class McpProtocolElicitRequest;
class McpProtocolJSONRPCResultResponse;
class McpProtocolJSONRPCErrorResponse;
class McpProtocolStringSchema;
class McpProtocolNumberSchema;
class McpProtocolBooleanSchema;
class McpProtocolUntitledSingleSelectEnumSchema;
class McpProtocolTitledSingleSelectEnumSchema;
class McpProtocolUntitledMultiSelectEnumSchema;
class McpProtocolTitledMultiSelectEnumSchema;
class McpProtocolLegacyTitledEnumSchema;
class McpProtocolJSONRPCRequest;
class McpProtocolJSONRPCNotification;
class McpProtocolElicitRequestURLParams;
class McpProtocolElicitRequestFormParams;
class McpProtocolCreateMessageResult;
class McpProtocolElicitResult;
class McpProtocolListRootsResult;
}
/*!
 * \namespace TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils
 * \inmodule TextAutoGenerateTextMcpProtocolCore
 * \inheaderfile TextAutoGenerateTextMcpProtocolCore/McpProtocolUtils
 */
namespace TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils
{
using RequestId = std::variant<QString, qint64>;

using ProgressToken = std::variant<QString, qint64>;

/*!
 * "_meta" keys used by the stateless protocol (2026-07-28).
 */
inline constexpr QLatin1StringView metaProtocolVersionKey{"io.modelcontextprotocol/protocolVersion"};
inline constexpr QLatin1StringView metaClientCapabilitiesKey{"io.modelcontextprotocol/clientCapabilities"};
inline constexpr QLatin1StringView metaClientInfoKey{"io.modelcontextprotocol/clientInfo"};
inline constexpr QLatin1StringView metaServerInfoKey{"io.modelcontextprotocol/serverInfo"};
inline constexpr QLatin1StringView metaLogLevelKey{"io.modelcontextprotocol/logLevel"};

using EmbeddedResourceResource = std::variant<McpProtocolTextResourceContents, McpProtocolBlobResourceContents>;

using CompleteRequestParamsRef = std::variant<McpProtocolPromptReference, McpProtocolResourceTemplateReference>;

using ClientRequest = std::variant<McpProtocolInitializeRequest,
                                   McpProtocolPingRequest,
                                   McpProtocolListResourcesRequest,
                                   McpProtocolListResourceTemplatesRequest,
                                   McpProtocolReadResourceRequest,
                                   McpProtocolSubscribeRequest,
                                   McpProtocolUnsubscribeRequest,
                                   McpProtocolListPromptsRequest,
                                   McpProtocolGetPromptRequest,
                                   McpProtocolListToolsRequest,
                                   McpProtocolCallToolRequest,
                                   McpProtocolGetTaskRequest,
                                   McpProtocolGetTaskPayloadRequest,
                                   McpProtocolCancelTaskRequest,
                                   McpProtocolListTasksRequest,
                                   McpProtocolSetLevelRequest,
                                   McpProtocolCompleteRequest,
                                   McpProtocolDiscoverRequest,
                                   McpProtocolSubscriptionsListenRequest>;

using ContentBlock =
    std::variant<McpProtocolTextContent, McpProtocolImageContent, McpProtocolAudioContent, McpProtocolResourceLink, McpProtocolEmbeddedResource>;

using Cursor = QString;

using EmptyResult = McpProtocolResult;

using ElicitResultContentValue = std::variant<QStringList, QString, int, double, bool>;

using ElicitResultContent = QMap<QString, ElicitResultContentValue>;
/*!
 */
enum class Role : uint8_t {
    Unknown,
    Assistant,
    User,
};

/*!
 */
enum class ProtocolVersion : uint8_t {
    Unknown = 0,
    V2024_11_05,
    V2025_03_26,
    V2025_06_18,
    V2025_11_25,
    V2026_07_28,
};

/*!
 */
enum class LoggingLevel : uint8_t {
    Debug,
    Info,
    Notice,
    Warning,
    Error,
    Critical,
    Alert,
    Emergency,
    Unknown,
};

/*!
 * Value of the "resultType" field of a result (protocol 2026-07-28).
 */
enum class ResultType : uint8_t {
    Complete,
    InputRequired,
    Unknown,
};

/*!
 */
enum class TaskStatus : uint8_t {
    Cancelled,
    Completed,
    Failed,
    InputRequired,
    Working,
    Unknown,
};

/*!
 */
enum class CacheScope : uint8_t {
    Public,
    Private,
    Unknown,
};
using ServerNotification = std::variant<McpProtocolCancelledNotification,
                                        McpProtocolProgressNotification,
                                        McpProtocolResourceListChangedNotification,
                                        McpProtocolResourceUpdatedNotification,
                                        McpProtocolPromptListChangedNotification,
                                        McpProtocolToolListChangedNotification,
                                        McpProtocolTaskStatusNotification,
                                        McpProtocolLoggingMessageNotification,
                                        McpProtocolElicitationCompleteNotification,
                                        McpProtocolSubscriptionsAcknowledgedNotification>;

using ClientNotification = std::variant<McpProtocolCancelledNotification,
                                        McpProtocolInitializedNotification,
                                        McpProtocolProgressNotification,
                                        McpProtocolTaskStatusNotification,
                                        McpProtocolRootsListChangedNotification>;

using ServerResult = std::variant<McpProtocolResult,
                                  McpProtocolInitializeResult,
                                  McpProtocolListResourcesResult,
                                  McpProtocolListResourceTemplatesResult,
                                  McpProtocolReadResourceResult,
                                  McpProtocolListPromptsResult,
                                  McpProtocolGetPromptResult,
                                  McpProtocolListToolsResult,
                                  McpProtocolCallToolResult,
                                  McpProtocolGetTaskResult,
                                  McpProtocolGetTaskPayloadResult,
                                  McpProtocolCancelTaskResult,
                                  McpProtocolListTasksResult,
                                  McpProtocolCompleteResult,
                                  McpProtocolDiscoverResult,
                                  McpProtocolSubscriptionsListenResult>;

using ClientResult = std::variant<McpProtocolResult,
                                  McpProtocolGetTaskResult,
                                  McpProtocolGetTaskPayloadResult,
                                  McpProtocolCancelTaskResult,
                                  McpProtocolListTasksResult,
                                  McpProtocolCreateMessageResult,
                                  McpProtocolListRootsResult,
                                  McpProtocolElicitResult>;

using ServerRequest = std::variant<McpProtocolPingRequest,
                                   McpProtocolGetTaskRequest,
                                   McpProtocolGetTaskPayloadRequest,
                                   McpProtocolCancelTaskRequest,
                                   McpProtocolListTasksRequest,
                                   McpProtocolCreateMessageRequest,
                                   McpProtocolListRootsRequest,
                                   McpProtocolElicitRequest>;

using SamplingMessageContentBlock =
    std::variant<McpProtocolTextContent, McpProtocolImageContent, McpProtocolAudioContent, McpProtocolToolUseContent, McpProtocolToolResultContent>;

using ElicitRequestParams = std::variant<McpProtocolElicitRequestURLParams, McpProtocolElicitRequestFormParams>;

using CreateMessageResultContent = std::variant<McpProtocolTextContent,
                                                McpProtocolImageContent,
                                                McpProtocolAudioContent,
                                                McpProtocolToolUseContent,
                                                McpProtocolToolResultContent,
                                                QList<SamplingMessageContentBlock>>;

using PrimitiveSchemaDefinition = std::variant<McpProtocolStringSchema,
                                               McpProtocolNumberSchema,
                                               McpProtocolBooleanSchema,
                                               McpProtocolUntitledSingleSelectEnumSchema,
                                               McpProtocolTitledSingleSelectEnumSchema,
                                               McpProtocolUntitledMultiSelectEnumSchema,
                                               McpProtocolTitledMultiSelectEnumSchema,
                                               McpProtocolLegacyTitledEnumSchema>;

using SingleSelectEnumSchema = std::variant<McpProtocolUntitledSingleSelectEnumSchema, McpProtocolTitledSingleSelectEnumSchema>;

using MultiSelectEnumSchema = std::variant<McpProtocolUntitledMultiSelectEnumSchema, McpProtocolTitledMultiSelectEnumSchema>;

using EnumSchema = std::variant<McpProtocolUntitledSingleSelectEnumSchema,
                                McpProtocolTitledSingleSelectEnumSchema,
                                McpProtocolUntitledMultiSelectEnumSchema,
                                McpProtocolTitledMultiSelectEnumSchema,
                                McpProtocolLegacyTitledEnumSchema>;

using JSONRPCResponse = std::variant<McpProtocolJSONRPCResultResponse, McpProtocolJSONRPCErrorResponse>;

using JSONRPCMessage =
    std::variant<McpProtocolJSONRPCRequest, McpProtocolJSONRPCNotification, McpProtocolJSONRPCResultResponse, McpProtocolJSONRPCErrorResponse>;

[[nodiscard]] QString getProgressTokenValue(const TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::ProgressToken &token);

[[nodiscard]] ClientNotification clientNotificationFromJson(const QJsonValue &val);
[[nodiscard]] QJsonValue clientNotificationToJson(const ClientNotification &val);

[[nodiscard]] std::optional<TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::EmbeddedResourceResource>
embeddedResourceResourceFromJson(const QJsonValue &val);
[[nodiscard]] QJsonValue embeddedResourceResourceToJson(const EmbeddedResourceResource &val);

/*!
 */
[[nodiscard]] TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT RequestId requestIdFromJson(const QJsonValue &val);
/*!
 */
[[nodiscard]] TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QJsonValue requestIdToJson(const RequestId &val);
// JSON-RPC request id must be a string or a number
/*!
 */
[[nodiscard]] TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT bool isValidRequestId(const QJsonValue &val);

[[nodiscard]] ProgressToken progressTokenFromJson(const QJsonValue &val);
[[nodiscard]] QJsonValue progressTokenToJson(const ProgressToken &val);

/*!
 */
[[nodiscard]] TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QString convertRoleToString(McpProtocolUtils::Role role);
/*!
 */
[[nodiscard]] TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT McpProtocolUtils::Role convertRoleFromString(const QString &str);

/*!
 */
[[nodiscard]] TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QString convertProtocolVersionToString(McpProtocolUtils::ProtocolVersion version);
/*!
 */
[[nodiscard]] TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT McpProtocolUtils::ProtocolVersion convertProtocolVersionFromString(const QString &str);
/*!
 * Returns true when \a version can be negotiated with the initialize handshake.
 * Protocol 2026-07-28 removed initialize: it uses server/discover instead.
 */
[[nodiscard]] TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT bool isInitializeProtocolVersion(McpProtocolUtils::ProtocolVersion version);
/*!
 * Returns versions negotiated with the initialize handshake, newest first.
 */
[[nodiscard]] TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QStringList initializeProtocolVersions();

/*!
 * Returns the "resource not found" error code to send for \a version.
 * Protocol 2026-07-28 moved it from -32002 to -32602 (Invalid Params).
 * Unknown versions keep the legacy code.
 */
[[nodiscard]] TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT int resourceNotFoundErrorCode(McpProtocolUtils::ProtocolVersion version);

/*!
 */
[[nodiscard]] TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QString convertLoggingLevelToString(McpProtocolUtils::LoggingLevel level);
/*!
 */
[[nodiscard]] TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT McpProtocolUtils::LoggingLevel convertLoggingLevelFromString(const QString &str);

/*!
 */
[[nodiscard]] TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QString convertTaskStatusToString(McpProtocolUtils::TaskStatus status);
/*!
 */
[[nodiscard]] TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT McpProtocolUtils::TaskStatus convertTaskStatusFromString(const QString &str);

/*!
 */
[[nodiscard]] TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QString convertResultTypeToString(McpProtocolUtils::ResultType type);
/*!
 * Returns ResultType::Unknown for an unrecognized value.
 */
[[nodiscard]] TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT McpProtocolUtils::ResultType convertResultTypeFromString(const QString &str);

/*!
 */
[[nodiscard]] TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QString convertCacheScopeToString(McpProtocolUtils::CacheScope scope);
/*!
 */
[[nodiscard]] TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT McpProtocolUtils::CacheScope convertCacheScopeFromString(const QString &str);

[[nodiscard]] QJsonObject contentBlocktoJson(const TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::ContentBlock &val);
[[nodiscard]] std::optional<TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::ContentBlock> contentBlockFromJson(const QJsonValue &val);
[[nodiscard]] QJsonObject clientRequestToJson(const TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::ClientRequest &val);
[[nodiscard]] TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::ClientRequest clientRequestFromJson(const QJsonValue &val);

[[nodiscard]] QJsonObject serverNotificationToJson(const ServerNotification &val);
[[nodiscard]] TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::ServerNotification serverNotificationFromJson(const QJsonValue &val);

[[nodiscard]] QJsonObject samplingMessageContentBlockToJson(const SamplingMessageContentBlock &val);
[[nodiscard]] std::optional<TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::SamplingMessageContentBlock>
samplingMessageContentBlockFromJson(const QJsonValue &val);

[[nodiscard]] QJsonValue createMessageResultContentToJson(const CreateMessageResultContent &val);
[[nodiscard]] TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::CreateMessageResultContent createMessageResultContentFromJson(const QJsonValue &val);

[[nodiscard]] QJsonValue completeRequestParamsRefToJson(const CompleteRequestParamsRef &val);
[[nodiscard]] TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::CompleteRequestParamsRef completeRequestParamsRefFromJson(const QJsonValue &val);

[[nodiscard]] QJsonValue JSONRPCResponseToJson(const JSONRPCResponse &val);
[[nodiscard]] TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::JSONRPCResponse JSONRPCResponseFromJson(const QJsonValue &val);

[[nodiscard]] QJsonValue serverResultToJson(const ServerResult &val);
[[nodiscard]] TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::ServerResult serverResultFromJson(const QJsonValue &val);

[[nodiscard]] QJsonValue clientResultToJson(const ClientResult &val);
[[nodiscard]] TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::ClientResult clientResultFromJson(const QJsonValue &val);

[[nodiscard]] QJsonValue elicitResultContentValueToJson(const ElicitResultContentValue &val);
[[nodiscard]] TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::ElicitResultContentValue elicitResultContentValueFromJson(const QJsonValue &val);

[[nodiscard]] QJsonObject elicitResultContentToJson(const ElicitResultContent &val);
[[nodiscard]] TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::ElicitResultContent elicitResultContentFromJson(const QJsonObject &obj);

[[nodiscard]] QJsonValue enumSchemaToJson(const EnumSchema &val);
[[nodiscard]] TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::EnumSchema enumSchemaFromJson(const QJsonValue &val);

[[nodiscard]] QJsonValue primitiveSchemaDefinitionToJson(const PrimitiveSchemaDefinition &val);
[[nodiscard]] std::optional<TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::PrimitiveSchemaDefinition>
primitiveSchemaDefinitionFromJson(const QJsonValue &val);

[[nodiscard]] QJsonValue elicitRequestParamsToJson(const ElicitRequestParams &val);
[[nodiscard]] TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::ElicitRequestParams elicitRequestParamsFromJson(const QJsonValue &val);

/*!
 */
[[nodiscard]] TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QString
getCompleteRequestParamsRef(const TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::CompleteRequestParamsRef &token);
}
TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::ProgressToken &t);
TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolUtils::Role &t);
