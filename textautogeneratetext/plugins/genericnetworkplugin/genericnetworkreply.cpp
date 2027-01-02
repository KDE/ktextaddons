/*
  SPDX-FileCopyrightText: 2025-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "genericnetworkreply.h"
#include "autogeneratetext_genericnetwork_debug.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>

using namespace Qt::Literals::StringLiterals;

namespace
{
[[nodiscard]] QString serverErrorMessage(const QByteArray &body)
{
    const QJsonDocument doc = QJsonDocument::fromJson(body);
    // Gemini wraps the error object in an array
    const QJsonObject obj = doc.isArray() ? doc.array().at(0).toObject() : doc.object();
    // OpenAI: {"error":{"message":"..."}}, Mistral: {"message":"..."} or {"detail":[...]}
    const QJsonValue error = obj["error"_L1];
    for (const QJsonValue &value : {error.toObject().value("message"_L1), error, obj["message"_L1], obj["detail"_L1]}) {
        if (value.isString() && !value.toString().isEmpty()) {
            return value.toString();
        }
    }
    return QString::fromUtf8(doc.toJson(QJsonDocument::Compact));
}
}

GenericNetworkReply::GenericNetworkReply(QNetworkReply *netReply, RequestTypes requestType, QObject *parent)
    : TextAutoGenerateText::TextAutoGenerateReply{netReply, requestType, parent}
{
    connect(mReply, &QNetworkReply::errorOccurred, mReply, [this](QNetworkReply::NetworkError e) {
        qCWarning(AUTOGENERATETEXT_GENERICNETWORK_LOG)
            << "GenericNetworkReply HTTP error:" << e << mReply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() << mReply->url();
    });
    connect(mReply, &QNetworkReply::finished, mReply, [this] {
        qCDebug(AUTOGENERATETEXT_GENERICNETWORK_LOG) << "GenericNetworkReply response finished";
        if (const auto e = mReply->error(); e != QNetworkReply::NoError && e != QNetworkReply::OperationCanceledError) {
            QString message = mReply->errorString();
            if (const QString serverError = serverErrorMessage(mReply->readAll()); !serverError.isEmpty()) {
                message = u"%1 (%2)"_s.arg(serverError, message);
            }
            qCWarning(AUTOGENERATETEXT_GENERICNETWORK_LOG) << "Server error:" << message;
            Q_EMIT errorOccurred(e, message);
        }
        Q_EMIT finished();
    });
    connect(mReply, &QNetworkReply::downloadProgress, mReply, [this](qint64 received, qint64 /*total*/) {
        if (mReply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() >= 400) {
            // Keep the error body for the finished handler
            return;
        }
        QByteArray data = mReply->read(received - mReceivedSize);
        data.replace("data: ", "");
        mIncompleteTokens += data;
        qCDebug(AUTOGENERATETEXT_GENERICNETWORK_LOG) << " data " << mIncompleteTokens;
        mReceivedSize = received;

        switch (mRequestType) {
        case RequestTypes::DownloadModel: {
            break;
        }
        case RequestTypes::DeleteModel:
        case RequestTypes::CreateModel:
        case RequestTypes::Unknown:
            break;
        case RequestTypes::ShowModelInfo:
            mTokens.append(QJsonDocument::fromJson(mIncompleteTokens));
            break;
        case RequestTypes::StreamingChat: {
            auto completeTokens = mIncompleteTokens.split('\n');
            if (completeTokens.size() <= 1) {
                return;
            }
            // qDebug() << " completeTokens " << completeTokens;
            mIncompleteTokens = completeTokens.last();
            completeTokens.removeLast();

            mTokens.reserve(mTokens.count() + completeTokens.count());
            for (const auto &tok : std::as_const(completeTokens)) {
                if (tok.isEmpty()) {
                    continue;
                }
                // Message send by server => it's not a json element
                if (tok != "[DONE]") {
                    const QJsonDocument doc = QJsonDocument::fromJson(tok);
                    mTokens.append(doc);
                    accumulateStreamedToken(doc);
                }
            }
            break;
        }
        case RequestTypes::StreamingGenerate:
            break;
        case RequestTypes::StreamingResponses:
            // TODO
            break;
        }

        Q_EMIT contentAdded();
    });
}

GenericNetworkReply::~GenericNetworkReply() = default;

TextAutoGenerateText::TextAutoGenerateReply::Response GenericNetworkReply::readResponse() const
{
    TextAutoGenerateText::TextAutoGenerateReply::Response ret;
    switch (mRequestType) {
    case RequestTypes::DownloadModel:
    case RequestTypes::DeleteModel:
    case RequestTypes::CreateModel:
    case RequestTypes::Unknown:
    case RequestTypes::ShowModelInfo:
    case RequestTypes::StreamingGenerate:
        break;
    case RequestTypes::StreamingResponses:
        // TODO
        break;
    case RequestTypes::StreamingChat:
        // Already folded in by accumulateStreamedToken() as the tokens arrived.
        return mStreamedResponse;
    }
    return ret;
}

void GenericNetworkReply::accumulateStreamedToken(const QJsonDocument &tok)
{
    if (mRequestType != RequestTypes::StreamingChat) {
        return;
    }
    // qDebug() << " tok" << tok;
    if (const QJsonArray choicesArray = tok["choices"_L1].toArray(); !choicesArray.isEmpty()) {
        const QJsonObject firstObject = choicesArray.at(0).toObject();
        const QJsonObject deltaObject = firstObject["delta"_L1].toObject();
        if (const QJsonValue contentValue = deltaObject.value("content"_L1); !contentValue.isUndefined()) {
            if (contentValue.isArray()) {
                accumulateContentChunks(contentValue.toArray());
            } else {
                mStreamedResponse.response += contentValue.toString();
            }
        }
        if (const QJsonValue toolCallsValue = deltaObject.value("tool_calls"_L1); !toolCallsValue.isUndefined()) {
            const QJsonArray toolCallResponse = toolCallsValue.toArray();
            qDebug() << " tool_calls: " << toolCallResponse;
            mStreamedResponse.info = accumulateToolCallsOpenAI(toolCallResponse);
        }
    }
    // TODO use "usage" in openAI api
    // "usage":{"completion_tokens":478,"prompt_tokens":46,"prompt_tokens_details":{"cached_tokens":0},"total_tokens":524}}
    // Only the last token carries the usage, so each token simply overwrites it.
    TextAutoGenerateText::TextAutoGenerateTextReplyInfo replyInfo;
    replyInfo.replyType = TextAutoGenerateText::TextAutoGenerateTextReplyInfo::ReplyType::OpenAI;
    const auto usage = tok["usage"_L1].toObject();
    replyInfo.tokenCount = usage["total_tokens"_L1].toVariant().toULongLong();
    replyInfo.completionTokens = usage["completion_tokens"_L1].toVariant().toULongLong();
    replyInfo.promptTokens = usage["prompt_tokens"_L1].toVariant().toULongLong();
    mStreamedResponse.replyInfo = replyInfo;
}

void GenericNetworkReply::accumulateContentChunks(const QJsonArray &chunks)
{
    // [{"type":"thinking","thinking":[{"type":"text","text":"..."}]},{"type":"text","text":"..."}]
    for (const auto &value : chunks) {
        const QJsonObject chunk = value.toObject();
        const QString type = chunk["type"_L1].toString();
        if (type == "text"_L1) {
            mStreamedResponse.response += chunk["text"_L1].toString();
        } else if (type == "thinking"_L1) {
            const QJsonArray thinkingChunks = chunk["thinking"_L1].toArray();
            for (const auto &thinking : thinkingChunks) {
                mStreamedResponse.thinking += thinking.toObject()["text"_L1].toString();
            }
        }
    }
}

#include "moc_genericnetworkreply.cpp"
