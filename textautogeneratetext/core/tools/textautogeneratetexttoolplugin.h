/*
  SPDX-FileCopyrightText: 2025-2026 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once
#include "textautogeneratetextcore_export.h"
#include <QJsonObject>
#include <QObject>
#include <TextAutoGenerateText/TextAutoGenerateAttachmentUtils>
#include <TextAutoGenerateText/TextAutoGenerateReply>
#include <TextAutoGenerateText/TextAutoGenerateTextToolPluginProperty>
namespace TextAutoGenerateText
{
class TextAutoGenerateTextToolPluginJob;
/*!
 * \class TextAutoGenerateText::TextAutoGenerateTextToolPlugin
 * \brief The TextAutoGenerateTextToolPlugin class
 * \author Laurent Montel <montel@kde.org>
 * \inmodule TextAutoGenerateText
 * \inheaderfile TextAutoGenerateText/TextAutoGenerateTextToolPlugin
 */
class TEXTAUTOGENERATETEXTCORE_EXPORT TextAutoGenerateTextToolPlugin : public QObject
{
    Q_OBJECT
public:
    /*!
     * \class TextAutoGenerateText::TextAutoGenerateTextToolPlugin::TextToolPluginInfo
     * \inmodule TextAutoGenerateTextCore
     * \inheaderfile TextAutoGenerateText/TextAutoGenerateTextToolPlugin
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
     * \enum TextAutoGenerateText::TextAutoGenerateTextToolPlugin::TextToolRisk
     * \brief Describes the impact a tool can have when it is called.
     *
     * \value ReadOnly
     *        The tool only reads data and has no side effect.
     * \value Write
     *        The tool can create, modify or delete data.
     * \value Execute
     *        The tool can run commands or programs.
     */
    enum class TextToolRisk : uint8_t {
        ReadOnly,
        Write,
        Execute,
    };
    Q_ENUM(TextToolRisk)

    /*!
     * \enum TextAutoGenerateText::TextAutoGenerateTextToolPlugin::TextToolCategory
     * \brief Describes the category of a tool.
     *
     * \value Unknown
     *        The tool defines no category or fits no other category.
     * \value File
     *        The tool works on files.
     * \value System
     *        The tool interacts with the operating system.
     * \value Web
     *        The tool accesses the web.
     * \value Pim
     *        The tool accesses KDE PIM data.
     */
    enum class TextToolCategory : uint8_t {
        Unknown = 0,
        File,
        System,
        Web,
        Pim,
    };
    Q_ENUM(TextToolCategory)

    /*!
     */
    explicit TextAutoGenerateTextToolPlugin(QObject *parent = nullptr);
    /*!
     */
    ~TextAutoGenerateTextToolPlugin() override;

    /*!
     */
    [[nodiscard]] virtual QString displayName() const = 0;
    /*!
     */
    [[nodiscard]] virtual QString description() const = 0;
    /*!
     */
    [[nodiscard]] virtual int order() const = 0;

    /*!
     */
    [[nodiscard]] QJsonObject metadata();

    /*!
     */
    [[nodiscard]] bool enabled() const;
    /*!
     */
    void setEnabled(bool newEnabled);

    /*!
     */
    [[nodiscard]] QByteArray toolNameId() const;
    /*!
     */
    void setToolNameId(const QByteArray &newToolName);

    /*!
     */
    virtual void showConfigureDialog(QWidget *parent = nullptr);

    /*!
     */
    [[nodiscard]] bool isValid() const;

    /*!
     */
    [[nodiscard]] QList<TextAutoGenerateTextToolPluginProperty> properties() const;
    /*!
     */
    void setProperties(const QList<TextAutoGenerateTextToolPluginProperty> &newProperties);

    /*!
     */
    [[nodiscard]] virtual TextAutoGenerateText::TextAutoGenerateTextToolPluginJob *callTool() = 0;

    /*!
     */
    [[nodiscard]] virtual QString iconName() const;

    /*!
     */
    [[nodiscard]] QStringList required() const;
    /*!
     */
    void setRequired(const QStringList &newRequired);

    /*!
     * \brief isAvailable
     * \return
     */
    [[nodiscard]] virtual bool isAvailable() const;

    /*!
     * \brief Returns the impact this tool can have when it is called.
     *
     * The default implementation returns TextToolRisk::ReadOnly.
     * Reimplement it in tools that modify data or run commands.
     */
    [[nodiscard]] virtual TextToolRisk risk() const;

    /*!
     * \brief Returns the text shown to the user when asking to confirm a call of this tool with \a arguments.
     *
     * The default implementation returns one "key: value" line per argument.
     * Reimplement it to show something more readable, for example the command that will be run.
     */
    [[nodiscard]] virtual QString confirmationDetails(const QList<TextAutoGenerateText::TextAutoGenerateReply::ToolCallArgument> &arguments) const;

    /*!
     * \brief Returns the category of the tool.
     *
     * The default implementation returns TextToolCategory::Unknown.
     * Reimplement it in tools that define a category.
     */
    [[nodiscard]] virtual TextToolCategory toolCategory() const;

protected:
    /*!
     */
    [[nodiscard]] QJsonObject generateMetadata() const;
    /*!
     */
    QList<TextAutoGenerateTextToolPluginProperty> mProperties;
    /*!
     */
    QStringList mRequired;
    /*!
     */
    QByteArray mToolNameId;
    /*!
     */
    QJsonObject mMetaData;
    /*!
     */
    bool mEnabled = true;
};
}
TEXTAUTOGENERATETEXTCORE_EXPORT QDebug operator<<(QDebug d, const TextAutoGenerateText::TextAutoGenerateTextToolPlugin::TextToolPluginInfo &t);
