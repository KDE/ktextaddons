/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once
#include "textautogeneratetextmcpprotocolcore_export.h"
#include <QJsonObject>
#include <QJsonValue>
#include <QMap>
#include <QString>
#include <optional>
class QDebug;
namespace TextAutoGenerateTextMcpProtocolCore
{
/*!
 * \class TextAutoGenerateTextMcpProtocolCore::McpProtocolClientCapabilities
 * \inmodule TextAutoGenerateTextMcpProtocolCore
 * \inheaderfile TextAutoGenerateTextMcpProtocolCore/McpProtocolClientCapabilities
 */
class TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT McpProtocolClientCapabilities
{
public:
    /*!
     * \class TextAutoGenerateTextMcpProtocolCore::McpProtocolClientCapabilities::Elicitation
     * \inmodule TextAutoGenerateTextMcpProtocolCore
     * \inheaderfile TextAutoGenerateTextMcpProtocolCore/McpProtocolClientCapabilities
     */
    struct TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT Elicitation {
        /*!
         */
        [[nodiscard]] bool operator==(const McpProtocolClientCapabilities::Elicitation &other) const;
        /*!
         */
        [[nodiscard]] static Elicitation fromJson(const QJsonObject &obj);
        /*!
         */
        [[nodiscard]] static QJsonObject toJson(const Elicitation &elicitation);
        /*!
         */
        std::optional<QMap<QString, QJsonValue>> mForm;
        /*!
         */
        std::optional<QMap<QString, QJsonValue>> mUrl;

        /*!
         */
        [[nodiscard]] std::optional<QMap<QString, QJsonValue>> form() const;
        /*!
         */
        void setForm(std::optional<QMap<QString, QJsonValue>> newForm);
        /*!
         */
        [[nodiscard]] std::optional<QMap<QString, QJsonValue>> url() const;
        /*!
         */
        void setUrl(std::optional<QMap<QString, QJsonValue>> newUrl);
    };

    /*!
     * \class TextAutoGenerateTextMcpProtocolCore::McpProtocolClientCapabilities::Roots
     * \inmodule TextAutoGenerateTextMcpProtocolCore
     * \inheaderfile TextAutoGenerateTextMcpProtocolCore/McpProtocolClientCapabilities
     */
    struct TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT Roots {
        /*!
         */
        [[nodiscard]] bool operator==(const McpProtocolClientCapabilities::Roots &other) const;
        /*!
         */
        [[nodiscard]] static Roots fromJson(const QJsonObject &obj);
        /*!
         */
        [[nodiscard]] static QJsonObject toJson(const Roots &roots);
        /*!
         */
        std::optional<bool> mListChanged;

        /*!
         */
        [[nodiscard]] std::optional<bool> listChanged() const;
        /*!
         */
        void setListChanged(std::optional<bool> newListChanged);
    };

    /*!
     * \class TextAutoGenerateTextMcpProtocolCore::McpProtocolClientCapabilities::Sampling
     * \inmodule TextAutoGenerateTextMcpProtocolCore
     * \inheaderfile TextAutoGenerateTextMcpProtocolCore/McpProtocolClientCapabilities
     */
    struct TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT Sampling {
        /*!
         */
        [[nodiscard]] bool operator==(const McpProtocolClientCapabilities::Sampling &other) const;
        /*!
         */
        [[nodiscard]] static Sampling fromJson(const QJsonObject &obj);
        /*!
         */
        [[nodiscard]] static QJsonObject toJson(const Sampling &sampling);

        /*!
         */
        [[nodiscard]] std::optional<QMap<QString, QJsonValue>> context() const;
        /*!
         */
        void setContext(std::optional<QMap<QString, QJsonValue>> newContext);
        /*!
         */
        [[nodiscard]] std::optional<QMap<QString, QJsonValue>> tools() const;
        /*!
         */
        void setTools(std::optional<QMap<QString, QJsonValue>> newTools);

        /*!
         */
        std::optional<QMap<QString, QJsonValue>> mContext;
        /*!
         */
        std::optional<QMap<QString, QJsonValue>> mTools;
    };
    /*!
     * \class TextAutoGenerateTextMcpProtocolCore::McpProtocolClientCapabilities::Tasks
     * \inmodule TextAutoGenerateTextMcpProtocolCore
     * \inheaderfile TextAutoGenerateTextMcpProtocolCore/McpProtocolClientCapabilities
     */
    struct TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT Tasks {
        /*!
         * \class TextAutoGenerateTextMcpProtocolCore::McpProtocolClientCapabilities::Tasks::Requests
         * \inmodule TextAutoGenerateTextMcpProtocolCore
         * \inheaderfile TextAutoGenerateTextMcpProtocolCore/McpProtocolClientCapabilities
         */
        struct TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT Requests {
            /*!
             * \class TextAutoGenerateTextMcpProtocolCore::McpProtocolClientCapabilities::Tasks::Requests::Elicitation
             * \inmodule TextAutoGenerateTextMcpProtocolCore
             * \inheaderfile TextAutoGenerateTextMcpProtocolCore/McpProtocolClientCapabilities
             */
            struct TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT Elicitation {
                /*!
                 */
                std::optional<QMap<QString, QJsonValue>> mCreate;

                /*!
                 */
                [[nodiscard]] bool operator==(const Elicitation &other) const;
                /*!
                 */
                [[nodiscard]] static Elicitation fromJson(const QJsonObject &obj);
                /*!
                 */
                [[nodiscard]] static QJsonObject toJson(const Elicitation &elicitation);

                /*!
                 */
                [[nodiscard]] std::optional<QMap<QString, QJsonValue>> create() const;
                /*!
                 */
                void setCreate(std::optional<QMap<QString, QJsonValue>> newCreate);
            };
            /*!
             * \class TextAutoGenerateTextMcpProtocolCore::McpProtocolClientCapabilities::Tasks::Requests::Sampling
             * \inmodule TextAutoGenerateTextMcpProtocolCore
             * \inheaderfile TextAutoGenerateTextMcpProtocolCore/McpProtocolClientCapabilities
             */
            struct TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT Sampling {
                /*!
                 */
                std::optional<QMap<QString, QJsonValue>> mCreateMessage;

                /*!
                 */
                [[nodiscard]] bool operator==(const Sampling &other) const;
                /*!
                 */
                [[nodiscard]] static Sampling fromJson(const QJsonObject &obj);
                /*!
                 */
                [[nodiscard]] static QJsonObject toJson(const Sampling &sampling);

                /*!
                 */
                [[nodiscard]] std::optional<QMap<QString, QJsonValue>> createMessage() const;
                /*!
                 */
                void setCreateMessage(std::optional<QMap<QString, QJsonValue>> newCreateMessage);
            };
            /*!
             */
            [[nodiscard]] bool operator==(const Requests &other) const;
            /*!
             */
            [[nodiscard]] static Requests fromJson(const QJsonObject &obj);
            /*!
             */
            [[nodiscard]] static QJsonObject toJson(const Requests &requests);

            /*!
             */
            std::optional<Elicitation> mElicitation;
            /*!
             */
            std::optional<Sampling> mSampling;

            /*!
             */
            [[nodiscard]] std::optional<Sampling> sampling() const;
            /*!
             */
            void setSampling(std::optional<Sampling> newSampling);
            /*!
             */
            [[nodiscard]] std::optional<Elicitation> elicitation() const;
            /*!
             */
            void setElicitation(std::optional<Elicitation> newElicitation);
        };

        /*!
         */
        [[nodiscard]] bool operator==(const Tasks &other) const;
        /*!
         */
        [[nodiscard]] static Tasks fromJson(const QJsonObject &obj);
        /*!
         */
        [[nodiscard]] static QJsonObject toJson(const Tasks &tasks);

        /*!
         */
        std::optional<QMap<QString, QJsonValue>> mCancel;
        /*!
         */
        std::optional<QMap<QString, QJsonValue>> mList;
        /*!
         */
        std::optional<Requests> mRequests;

        /*!
         */
        [[nodiscard]] std::optional<QMap<QString, QJsonValue>> list() const;
        /*!
         */
        void setList(std::optional<QMap<QString, QJsonValue>> newList);
        /*!
         */
        [[nodiscard]] std::optional<QMap<QString, QJsonValue>> cancel() const;
        /*!
         */
        void setCancel(std::optional<QMap<QString, QJsonValue>> newCancel);
        /*!
         */
        [[nodiscard]] std::optional<Requests> requests() const;
        /*!
         */
        void setRequests(std::optional<Requests> newRequests);
    };

    /*!
     */
    McpProtocolClientCapabilities();

    /*!
     */
    [[nodiscard]] bool operator==(const McpProtocolClientCapabilities &other) const;

    /*!
     */
    [[nodiscard]] static McpProtocolClientCapabilities fromJson(const QJsonObject &obj);
    /*!
     */
    [[nodiscard]] static QJsonObject toJson(const McpProtocolClientCapabilities &capabilities);

    /*!
     */
    [[nodiscard]] std::optional<Elicitation> elicitation() const;
    /*!
     */
    void setElicitation(std::optional<Elicitation> newElicitation);

    /*!
     */
    [[nodiscard]] std::optional<Roots> roots() const;
    /*!
     */
    void setRoots(std::optional<Roots> newRoots);

    /*!
     */
    [[nodiscard]] std::optional<Sampling> sampling() const;
    /*!
     */
    void setSampling(std::optional<Sampling> newSampling);

    /*!
     */
    [[nodiscard]] std::optional<QMap<QString, QJsonObject>> experimental() const;
    /*!
     */
    void setExperimental(std::optional<QMap<QString, QJsonObject>> newExperimental);

    /*!
     * Extensions supported (protocol 2026-07-28), by identifier (e.g. "io.modelcontextprotocol/tasks"),
     * with their settings. An empty object means that extension is supported.
     */
    [[nodiscard]] std::optional<QMap<QString, QJsonObject>> extensions() const;
    /*!
     */
    void setExtensions(std::optional<QMap<QString, QJsonObject>> newExtensions);
    /*!
     * Return true when extension \a identifier is in extensions().
     */
    [[nodiscard]] bool supportsExtension(QLatin1StringView identifier) const;

    /*!
     */
    [[nodiscard]] std::optional<Tasks> tasks() const;
    /*!
     */
    void setTasks(std::optional<Tasks> newTasks);

private:
    std::optional<Elicitation> mElicitation;
    std::optional<Roots> mRoots;
    std::optional<Sampling> mSampling;
    std::optional<QMap<QString, QJsonObject>> mExperimental;
    std::optional<QMap<QString, QJsonObject>> mExtensions;
    std::optional<Tasks> mTasks;
};
}
Q_DECLARE_TYPEINFO(TextAutoGenerateTextMcpProtocolCore::McpProtocolClientCapabilities, Q_RELOCATABLE_TYPE);
TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolClientCapabilities &t);
TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QDebug operator<<(QDebug d,
                                                             const TextAutoGenerateTextMcpProtocolCore::McpProtocolClientCapabilities::Elicitation &t);
TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolClientCapabilities::Roots &t);
TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolClientCapabilities::Sampling &t);
TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolClientCapabilities::Tasks &t);
TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QDebug operator<<(QDebug d,
                                                             const TextAutoGenerateTextMcpProtocolCore::McpProtocolClientCapabilities::Tasks::Requests &t);
TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QDebug
operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolClientCapabilities::Tasks::Requests::Sampling &t);
TEXTAUTOGENERATETEXTMCPPROTOCOLCORE_EXPORT QDebug
operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolClientCapabilities::Tasks::Requests::Elicitation &t);
