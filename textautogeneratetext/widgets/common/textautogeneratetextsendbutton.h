/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include "textautogeneratetext_private_export.h"
#include <QToolButton>
namespace TextAutoGenerateText
{
/*!
 * Round button which sends the message, or stops the answer in progress.
 */
class TEXTAUTOGENERATETEXT_TESTS_EXPORT TextAutoGenerateTextSendButton : public QToolButton
{
    Q_OBJECT
public:
    enum class Mode : uint8_t {
        Send,
        Stop,
    };
    Q_ENUM(Mode)

    explicit TextAutoGenerateTextSendButton(QWidget *parent = nullptr);
    ~TextAutoGenerateTextSendButton() override;

    [[nodiscard]] Mode mode() const;
    void setMode(Mode mode);

    [[nodiscard]] QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;

private:
    TEXTAUTOGENERATETEXT_NO_EXPORT void updateMode();
    Mode mMode = Mode::Send;
};
}
