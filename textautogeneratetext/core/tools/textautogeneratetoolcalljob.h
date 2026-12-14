/*
  SPDX-FileCopyrightText: 2025-2026 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once
#include "textautogeneratetextcore_private_export.h"
#include <QHash>
#include <QObject>
#include <TextAutoGenerateText/TextAutoGenerateReply>
#include <TextAutoGenerateText/TextAutoGenerateTextToolPlugin>
#include <optional>

namespace TextAutoGenerateText
{
class TextAutoGenerateTextToolInternalInterface;
class TextAutoGenerateMcpToolsManager;
class TextAutoGenerateTextToolBaseJob;
class TextAutoGenerateTextToolPluginConfirmation;
/*!
 * \class TextAutoGenerateText::TextAutoGenerateToolCallJob
 * \brief The TextAutoGenerateToolCallJob class
 * \author Laurent Montel <montel@kde.org>
 * \inmodule TextAutoGenerateText
 * \inheaderfile TextAutoGenerateText/TextAutoGenerateToolCallJob
 */
class TEXTAUTOGENERATETEXTCORE_TESTS_EXPORT TextAutoGenerateToolCallJob : public QObject
{
    Q_OBJECT
public:
    /*!
     * \brief Constructs a new TextAutoGenerateToolCallJob
     * \param chatId The ID of the chat
     * \param uuid The UUID of the tool call
     * \param info The tool call argument information
     * \param parent The parent object
     */
    explicit TextAutoGenerateToolCallJob(const QByteArray &chatId,
                                         const QByteArray &uuid,
                                         const QList<TextAutoGenerateReply::ToolCallArgumentInfo> &info,
                                         QObject *parent = nullptr);
    /*!
     * \brief Destroys the TextAutoGenerateToolCallJob object
     */
    ~TextAutoGenerateToolCallJob() override;
    /*!
     * \brief Starts the tool call job
     */
    void start();

    /*!
     * \brief Returns whether the tool call job can be started
     * \return True if the job can start, false otherwise
     */
    [[nodiscard]] bool canStart() const;

    /*!
     * \brief Cancels running tool calls. Running MCP requests are cancelled on server.
     * finished() and toolResults() are not emitted.
     */
    void cancel();

    /*!
     */
    [[nodiscard]] TextAutoGenerateTextToolInternalInterface *textAutoGenerateTextToolInternalInterface() const;
    /*!
     */
    void setTextAutoGenerateTextToolInternalInterface(TextAutoGenerateTextToolInternalInterface *newTextAutoGenerateTextToolInternalInterface);

    /*!
     * Used to call tools of MCP servers
     */
    void setTextAutoGenerateMcpToolsManager(TextAutoGenerateMcpToolsManager *newTextAutoGenerateMcpToolsManager);
    /*!
     * Tools selected by user: when defined, only these MCP tools can be called
     */
    void setActiveTools(const QList<QByteArray> &activeTools);

    /*!
     * Used to ask user before running tool plugins which modify data or run commands.
     * Without it tool plugins are called without confirmation.
     */
    void setTextAutoGenerateTextToolPluginConfirmation(TextAutoGenerateTextToolPluginConfirmation *confirmation);

Q_SIGNALS:
    /*!
     * \brief Emitted when tool processing is in progress
     * \param str The progress message
     */
    void toolInProgress(const QString &str);
    /*!
     * \brief Emitted when the tool call is finished
     * \param info The result information from the tool
     */
    void finished(const TextAutoGenerateText::TextAutoGenerateTextToolPlugin::TextToolPluginInfo &info);
    /*!
     * \brief Emitted before finished() with result of each tool call (tool call id, result), in order of tool calls
     */
    void toolResults(const QList<std::pair<QByteArray, QString>> &results);

private:
    [[nodiscard]] TEXTAUTOGENERATETEXTCORE_NO_EXPORT TextAutoGenerateText::TextAutoGenerateTextToolBaseJob *
    createJob(const TextAutoGenerateText::TextAutoGenerateReply::ToolCallArgumentInfo &info);
    TEXTAUTOGENERATETEXTCORE_NO_EXPORT void jobFinished(TextAutoGenerateText::TextAutoGenerateTextToolBaseJob *job,
                                                        const QString &content,
                                                        const QByteArray &toolIdentifier,
                                                        const QList<TextAutoGenerateAttachmentUtils::AttachmentElementInfo> &attachments);
    TEXTAUTOGENERATETEXTCORE_NO_EXPORT void emitFinished();
    TEXTAUTOGENERATETEXTCORE_NO_EXPORT void startJob(TextAutoGenerateText::TextAutoGenerateTextToolBaseJob *job);
    QList<TextAutoGenerateText::TextAutoGenerateTextToolBaseJob *> mListJob;
    const QByteArray mChatId;
    const QByteArray mMessageUuid;
    const QList<TextAutoGenerateReply::ToolCallArgumentInfo> mInfos;
    QStringList mResult;
    // Result of each tool call (same order as mInfos)
    QList<std::pair<QByteArray, QString>> mToolResults;
    QHash<TextAutoGenerateText::TextAutoGenerateTextToolBaseJob *, int> mJobIndex;
    QList<TextAutoGenerateAttachmentUtils::AttachmentElementInfo> mAttachments;
    QByteArray mToolIdentifier;
    TextAutoGenerateTextToolInternalInterface *mTextAutoGenerateTextToolInternalInterface = nullptr;
    TextAutoGenerateMcpToolsManager *mTextAutoGenerateMcpToolsManager = nullptr;
    TextAutoGenerateTextToolPluginConfirmation *mTextAutoGenerateTextToolPluginConfirmation = nullptr;
    std::optional<QList<QByteArray>> mActiveTools;
};
}
