/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include "textautogeneratetextcore_export.h"
#include <QAbstractListModel>
#include <TextAutoGenerateText/TextAutoGeneratePrompt>
namespace TextAutoGenerateText
{
/*!
 * \class TextAutoGenerateText::TextAutoGenerateTextPromptModel
 * \brief The TextAutoGenerateTextPromptModel class
 * \author Laurent Montel <montel@kde.org>
 * \inmodule TextAutoGenerateText
 * \inheaderfile TextAutoGenerateText/TextAutoGenerateTextPromptModel
 */
class TEXTAUTOGENERATETEXTCORE_EXPORT TextAutoGenerateTextPromptModel : public QAbstractListModel
{
    Q_OBJECT
public:
    /*!
     * \brief The PromptRoles enum
     */
    enum PromptRoles : uint16_t {
        Name = Qt::UserRole + 1,
        Description,
        PromptText,
        Enabled,
        Category,
        Identifier,
        Prompt,
    };
    /*!
     * Constructs a new TextAutoGenerateTextPromptModel object.
     * \param parent The parent QObject
     */
    explicit TextAutoGenerateTextPromptModel(QObject *parent = nullptr);
    /*!
     * Destroys the TextAutoGenerateTextPromptModel object.
     */
    ~TextAutoGenerateTextPromptModel() override;

    /*!
     * Returns the number of rows in the model.
     * \return The row count
     */
    [[nodiscard]] int rowCount(const QModelIndex & = {}) const override;
    /*!
     * Returns the data at the given index for the specified role.
     * \param index The model index
     * \param role The data role
     * \return The data value
     */
    [[nodiscard]] QVariant data(const QModelIndex &index, int role) const override;

    /*!
     * \brief prompts
     * \return
     */
    [[nodiscard]] QList<TextAutoGeneratePrompt> prompts() const;
    /*!
     * \brief setPrompt
     * \param newPrompt
     */
    void setPrompt(const QList<TextAutoGeneratePrompt> &newPrompt);

    /*!
     * \brief addPrompt
     * \param newPrompt
     */
    void addPrompt(const TextAutoGeneratePrompt &newPrompt);

    /*!
     * \brief removePrompt
     * \param uuid
     */
    void removePrompt(const QByteArray &uuid);

    /*!
     * \brief updatePrompt
     * \param prompt
     */
    void updatePrompt(const TextAutoGeneratePrompt &prompt);

private:
    [[nodiscard]] TEXTAUTOGENERATETEXTCORE_NO_EXPORT int indexFromIdentifier(const QByteArray &identifier) const;
    QList<TextAutoGeneratePrompt> mPrompts;
};
}
