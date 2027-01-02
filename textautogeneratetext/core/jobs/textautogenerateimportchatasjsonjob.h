/*
 * SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */
#pragma once

#include <TextAutoGenerateText/TextAutoGenerateImportChatBaseJob>
namespace TextAutoGenerateText
{
/*!
 * \class TextAutoGenerateText::TextAutoGenerateImportChatAsJsonJob
 * \brief The TextAutoGenerateImportChatAsJsonJob class
 * \author Laurent Montel <montel@kde.org>
 * \inmodule TextAutoGenerateText
 * \inheaderfile TextAutoGenerateText/TextAutoGenerateImportChatAsJsonJob
 */
class TEXTAUTOGENERATETEXTCORE_EXPORT TextAutoGenerateImportChatAsJsonJob : public TextAutoGenerateText::TextAutoGenerateImportChatBaseJob
{
    Q_OBJECT
public:
    /*!
     * \brief Constructs a new TextAutoGenerateImportChatAsJsonJob
     * \param parent The parent object
     */
    explicit TextAutoGenerateImportChatAsJsonJob(QObject *parent = nullptr);
    /*!
     * \brief Destroys the TextAutoGenerateImportChatAsJsonJob object
     */
    ~TextAutoGenerateImportChatAsJsonJob() override;

    /*!
     * \brief fileFilter
     * \return
     */
    [[nodiscard]] static QString fileFilter();

protected:
    /*!
     * \brief Imports the chat from JSON format
     */
    void importChat() override;
};
}
