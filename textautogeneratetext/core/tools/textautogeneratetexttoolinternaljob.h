/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once
#include "textautogeneratetextcore_export.h"
#include <TextAutoGenerateText/TextAutoGenerateAttachmentUtils>
#include <TextAutoGenerateText/TextAutoGenerateTextToolBaseJob>
#include <TextAutoGenerateText/TextAutoGenerateTextToolInternalProperty>
namespace TextAutoGenerateText
{
/*!
 * \class TextAutoGenerateText::TextAutoGenerateTextToolInternalJob
 * \brief The TextAutoGenerateTextToolInternalJob class
 * \author Laurent Montel <montel@kde.org>
 * \inmodule TextAutoGenerateText
 * \inheaderfile TextAutoGenerateText/TextAutoGenerateTextToolInternalJob
 */
class TEXTAUTOGENERATETEXTCORE_EXPORT TextAutoGenerateTextToolInternalJob : public TextAutoGenerateTextToolBaseJob
{
    Q_OBJECT
public:
    /*!
     * \class TextAutoGenerateText::TextAutoGenerateTextToolInternalJob::TextToolPluginInfo
     * \inmodule TextAutoGenerateTextCore
     * \inheaderfile TextAutoGenerateText/TextAutoGenerateTextToolInternalJob
     */
    struct TEXTAUTOGENERATETEXTCORE_EXPORT TextToolPluginInfo {
        /*!
         */
        QString content;
        /*!
         */
        QByteArray messageUuid;
        /*!
         */
        QByteArray chatId;
        /*!
         */
        QByteArray toolIdentifier;
        /*!
         */
        QList<TextAutoGenerateAttachmentUtils::AttachmentElementInfo> attachementInfoList;
    };

    /*!
     */
    explicit TextAutoGenerateTextToolInternalJob(QObject *parent = nullptr);
    /*!
     */
    ~TextAutoGenerateTextToolInternalJob() override;

    /*!
     */
    void start() override;

    /*!
     */
    [[nodiscard]] QList<TextAutoGenerateText::TextAutoGenerateTextToolInternalProperty> properties() const;
    /*!
     */
    void setProperties(const QList<TextAutoGenerateText::TextAutoGenerateTextToolInternalProperty> &newProperties);

    /*!
     */
    [[nodiscard]] virtual QByteArray toolName() const = 0;

Q_SIGNALS:
    /*!
     */
    void finished(const TextAutoGenerateText::TextAutoGenerateTextToolInternalJob::TextToolPluginInfo &info);

protected:
    /*!
     */
    QList<TextAutoGenerateText::TextAutoGenerateTextToolInternalProperty> mProperties;
};
}
TEXTAUTOGENERATETEXTCORE_EXPORT QDebug operator<<(QDebug d, const TextAutoGenerateText::TextAutoGenerateTextToolInternalJob::TextToolPluginInfo &t);
