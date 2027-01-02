/*
  SPDX-FileCopyrightText: 2025-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once
#include "textautogeneratebaselistview.h"
#include "textautogeneratetext_private_export.h"
#include <QPointer>
#include <TextAutoGenerateText/TextAutoGenerateAttachmentUtils>
namespace TextAutoGenerateText
{
class TextAutoGenerateManager;
class TextAutoGenerateMessagesModel;
class TEXTAUTOGENERATETEXT_TESTS_EXPORT TextAutoGenerateListView : public TextAutoGenerateBaseListView
{
    Q_OBJECT
public:
    explicit TextAutoGenerateListView(TextAutoGenerateText::TextAutoGenerateManager *manager, QWidget *parent = nullptr);
    ~TextAutoGenerateListView() override;

    void handleKeyPressEvent(QKeyEvent *ev);

    void scrollTo(const QModelIndex &index, ScrollHint hint = EnsureVisible) override;

    void editingFinished(const QByteArray &uuid);

    void setModel(QAbstractItemModel *newModel) override;

    void setSearchText(const QString &str);

    void slotFindNext();
    void slotFindPrev();

    /*!
     * Shows the chat \a chatId whatever the current chat of the manager is.
     * An empty \a chatId follows the current chat of the manager again.
     */
    void setChatId(const QByteArray &chatId);

protected:
    void leaveEvent(QEvent *event) override;
    [[nodiscard]] QString originalMessage(const QModelIndex &index) const override;

Q_SIGNALS:
    void editMessageRequested(const QModelIndex &index, const QList<QByteArray> &tools);
    void cancelRequested(const QByteArray &uuid);
    void refreshAnswerRequested(const QByteArray &chatId,
                                const QModelIndex &indexAnswer,
                                const QList<QByteArray> &tools,
                                const QList<TextAutoGenerateText::TextAutoGenerateAttachmentUtils::AttachmentElementInfo> &attachmentInfoLis);
    void updateNextPreviousButtons(bool nextEnabled, bool previousEnabled);
    /*!
     * Emitted when the model or its number of messages changes.
     * \a empty is false when there is no model.
     */
    void modelEmptyChanged(bool empty);
    /*!
     * Emitted when the view shows another chat, after modelEmptyChanged().
     */
    void displayedChatChanged();

private:
    TEXTAUTOGENERATETEXT_NO_EXPORT void handleMouseEvent(QMouseEvent *event) override;
    TEXTAUTOGENERATETEXT_NO_EXPORT void addSelectedMessageBackgroundAnimation(const QModelIndex &index);
    TEXTAUTOGENERATETEXT_NO_EXPORT void slotCancelRequested(const QModelIndex &index);
    TEXTAUTOGENERATETEXT_NO_EXPORT void slotEditMessage(const QModelIndex &index);
    TEXTAUTOGENERATETEXT_NO_EXPORT void addWaitingAnswerAnimation(const QModelIndex &index);
    TEXTAUTOGENERATETEXT_NO_EXPORT void slotRefreshRequested(const QModelIndex &index);
    TEXTAUTOGENERATETEXT_NO_EXPORT void slotCurrentChatIdChanged();
    TEXTAUTOGENERATETEXT_NO_EXPORT void slotUpdateView();
    TEXTAUTOGENERATETEXT_NO_EXPORT void goToMessageId(const QByteArray &uuid);
    TEXTAUTOGENERATETEXT_NO_EXPORT void slotRemoveRequested(const QModelIndex &index);
    TEXTAUTOGENERATETEXT_NO_EXPORT void clearEditingMode();
    TEXTAUTOGENERATETEXT_NO_EXPORT void slotRefreshMessage(const QByteArray &currentIdentifier, const QByteArray &previousIdentifier, int index);
    TEXTAUTOGENERATETEXT_NO_EXPORT void slotUpdateColors();
    TEXTAUTOGENERATETEXT_NO_EXPORT void slotForkRequested(const QModelIndex &index);
    TEXTAUTOGENERATETEXT_NO_EXPORT void slotShowToolExchangeDetails(const QModelIndex &index, int toolIndex);
    TEXTAUTOGENERATETEXT_NO_EXPORT void updateCurrentModel();
    TEXTAUTOGENERATETEXT_NO_EXPORT void slotModelContentChanged();
    [[nodiscard]] TEXTAUTOGENERATETEXT_NO_EXPORT QByteArray displayedChatId() const;
    QByteArray mMessageIdBeingEdited;
    QByteArray mChatId;
    QPointer<TextAutoGenerateMessagesModel> mCurrentModel;
};
}
