/*
  SPDX-FileCopyrightText: 2025-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include "core/textautogenerateattachmentutils.h"
#include "textautogeneratetext_private_export.h"
#include <QWidget>
class QToolButton;
namespace TextSpeechToText
{
class SpeechToTextToolButtonWidget;
}
namespace TextAutoGenerateText
{
class TextAutoGenerateTextLineEdit;
class TextAutoGenerateManager;
class TextAutoGenerateToolsWidget;
class TextAutoGenerateTextLineEditAttachmentWidget;
class TextAutoGenerateTextSendButton;
class TextAutoGenerateTextThinkingLevelComboBox;
/**
 * @brief The TextAutoGenerateTextLineEditWidget class
 * \author Laurent Montel <montel@kde.org>
 */
class TEXTAUTOGENERATETEXT_TESTS_EXPORT TextAutoGenerateTextLineEditWidget : public QWidget
{
    Q_OBJECT
public:
    explicit TextAutoGenerateTextLineEditWidget(TextAutoGenerateText::TextAutoGenerateManager *manager, QWidget *parent = nullptr);
    ~TextAutoGenerateTextLineEditWidget() override;

    [[nodiscard]] QString text() const;

    [[nodiscard]] QByteArray uuid() const;
    void setUuid(const QByteArray &newUuid);

    void setText(const QString &str);

    [[nodiscard]] QByteArray chatId() const;
    void setChatId(const QByteArray &newChatId);

    void setActivatedTools(const QList<QByteArray> &lst);
    void setDefaultActivatedTools();
    [[nodiscard]] QList<QByteArray> activatedTools() const;

    void prepareMessage(const QString &str, const QStringList &attachments, const QList<QByteArray> &tools);

    /*!
     * Sends \a prompt with the activated tools, without changing the text being typed.
     * Nothing is sent when the widget is disabled or an answer is in progress.
     */
    void sendPrompt(const QString &prompt);

protected:
    void paintEvent(QPaintEvent *event) override;
    [[nodiscard]] bool eventFilter(QObject *watched, QEvent *event) override;

Q_SIGNALS:
    void editingFinished(const QString &str,
                         const QByteArray &uuid,
                         const QList<QByteArray> &lstTools,
                         const QList<TextAutoGenerateText::TextAutoGenerateAttachmentUtils::AttachmentElementInfo> &attachmentInfoList);
    void keyPressed(QKeyEvent *ev);

private:
    TEXTAUTOGENERATETEXT_NO_EXPORT void clearLineEdit();
    TEXTAUTOGENERATETEXT_NO_EXPORT void updateEnableState();
    TEXTAUTOGENERATETEXT_NO_EXPORT void updateInProgress();
    TEXTAUTOGENERATETEXT_NO_EXPORT void updateSendButton();
    TEXTAUTOGENERATETEXT_NO_EXPORT void sendMessage();
    TEXTAUTOGENERATETEXT_NO_EXPORT void moveFocusToEditor(const QWidget *from);
    [[nodiscard]] TEXTAUTOGENERATETEXT_NO_EXPORT QByteArray displayedChatId() const;
    [[nodiscard]] TEXTAUTOGENERATETEXT_NO_EXPORT bool hasToolsSupport() const;
    TEXTAUTOGENERATETEXT_NO_EXPORT void slotCurrentModelChanged();
    TEXTAUTOGENERATETEXT_NO_EXPORT void updateAttachmentButton(bool state);
    TEXTAUTOGENERATETEXT_NO_EXPORT void updateThinkingLevels();
    TextAutoGenerateTextLineEdit *const mTextAutoGenerateTextLineEdit;
    TextAutoGenerateToolsWidget *const mTextAutoGenerateToolsWidget;
    TextAutoGenerateTextLineEditAttachmentWidget *const mTextLineEditAttachmentWidget;
    QWidget *const mButtonsWidget;
    TextAutoGenerateTextSendButton *const mSendMessage;
    QToolButton *const mAttachFile;
    TextAutoGenerateTextThinkingLevelComboBox *const mThinkingLevel;
    TextSpeechToText::SpeechToTextToolButtonWidget *const mSpeechToTextButton;
    TextAutoGenerateText::TextAutoGenerateManager *const mManager;
    QByteArray mUuid;
    QByteArray mChatId;
    bool mInProgress = false;
};
}
