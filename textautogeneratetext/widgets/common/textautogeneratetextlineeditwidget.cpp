/*
  SPDX-FileCopyrightText: 2025-2026 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "textautogeneratetextlineeditwidget.h"

#include "core/models/textautogeneratechatsmodel.h"
#include "core/textautogeneratemanager.h"
#include "core/textautogeneratetextplugin.h"
#include "textautogeneratetextglobalconfig.h"
#include "widgets/common/textautogeneratetextlineedit.h"
#include "widgets/common/textautogeneratetextlineeditattachmentwidget.h"
#include "widgets/common/textautogeneratetextsendbutton.h"
#include "widgets/common/textautogeneratetextthinkinglevelcombobox.h"
#include "widgets/common/textautogeneratetoolhandlers.h"
#include "widgets/toolswidget/textautogeneratetoolswidget.h"
#include <KLocalizedString>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QPainter>
#include <QToolButton>
#include <TextSpeechToText/SpeechToTextToolButtonWidget>

using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateText;
namespace
{
constexpr int frameMargin = 6;
constexpr int framePadding = 8;
constexpr qreal frameRadius = 14;

TextAutoGenerateToolsWidget *createToolsWidget(TextAutoGenerateManager *manager, TextAutoGenerateTextLineEditWidget *parent)
{
    if (manager) {
        // Must be defined before the tools widget connects to the MCP servers used by default
        TextAutoGenerateToolHandlers::addLineEdit(manager, parent);
    }
    return new TextAutoGenerateToolsWidget(manager, parent);
}
}
TextAutoGenerateTextLineEditWidget::TextAutoGenerateTextLineEditWidget(TextAutoGenerateText::TextAutoGenerateManager *manager, QWidget *parent)
    : QWidget{parent}
    , mTextAutoGenerateTextLineEdit(new TextAutoGenerateTextLineEdit(this))
    , mTextAutoGenerateToolsWidget(createToolsWidget(manager, this))
    , mTextLineEditAttachmentWidget(new TextAutoGenerateTextLineEditAttachmentWidget(this))
    , mButtonsWidget(new QWidget(this))
    , mSendMessage(new TextAutoGenerateTextSendButton(this))
    , mAttachFile(new QToolButton(this))
    , mThinkingLevel(new TextAutoGenerateTextThinkingLevelComboBox(this))
    , mSpeechToTextButton(new TextSpeechToText::SpeechToTextToolButtonWidget(this))
    , mManager(manager)
{
    auto topLayout = new QVBoxLayout(this);
    topLayout->setObjectName(u"topLayout"_s);
    const int margin = frameMargin + framePadding;
    topLayout->setContentsMargins(margin, margin, margin, margin);

    mTextLineEditAttachmentWidget->setObjectName(u"mTextLineEditAttachmentWidget"_s);
    topLayout->addWidget(mTextLineEditAttachmentWidget);

    mTextAutoGenerateTextLineEdit->setObjectName(u"mTextAutoGenerateTextLineEdit"_s);
    mTextAutoGenerateTextLineEdit->setFrameShape(QFrame::NoFrame);
    // The frame draws the background
    mTextAutoGenerateTextLineEdit->viewport()->setAutoFillBackground(false);
    mTextAutoGenerateTextLineEdit->installEventFilter(this);
    topLayout->addWidget(mTextAutoGenerateTextLineEdit, 0, Qt::AlignTop);

    auto bottomLayout = new QHBoxLayout;
    bottomLayout->setObjectName(u"bottomLayout"_s);
    bottomLayout->setContentsMargins(QMargins{});
    topLayout->addLayout(bottomLayout);

    mButtonsWidget->setObjectName(u"mButtonsWidget"_s);
    bottomLayout->addWidget(mButtonsWidget, 1);
    auto mainLayout = new QHBoxLayout(mButtonsWidget);
    mainLayout->setObjectName(u"mainLayout"_s);
    mainLayout->setContentsMargins(QMargins{});

    mAttachFile->setObjectName(u"mAttachFile"_s);
    mAttachFile->setToolTip(i18nc("@info:tooltip", "Attach File"));
    mainLayout->addWidget(mAttachFile);
    mAttachFile->setIcon(QIcon::fromTheme(u"mail-attachment-symbolic"_s));
    mAttachFile->setAutoRaise(true);

    connect(mAttachFile, &QToolButton::clicked, this, [this]() {
        const auto *plugin = mManager->textAutoGeneratePlugin();
        if (!plugin) {
            return;
        }
        const bool hasVisionSupport = plugin->hasVisionSupport();
        const bool hasOcrSupport = plugin->hasOcrSupport();
        const bool hasAudioSupport = plugin->hasAudioSupport();
        QStringList filterFiles;
        QStringList filters;
        if (hasVisionSupport || hasOcrSupport) {
            const QString filterType = u"*.png *.xpm *.jpg *.gif"_s;
            filterFiles << i18n("Image file %1", u"(%1)"_s.arg(filterType)); // TODO add more
            filters << filterType;
        }
        if (hasAudioSupport) {
            const QString filterType = u"*.mp3 *.wav *.ogg *.flac *.m4a"_s;
            filterFiles << i18n("Audio file %1", u"(%1)"_s.arg(filterType)); // TODO add more
            filters << filterType;
        }
        const QString filterType = u"*.txt *.md"_s;
        filterFiles << i18n("Text file %1", u"(%1)"_s.arg(filterType)); // TODO add more
        filters << filterType;
        if (filters.count() > 1) {
            filterFiles.prepend(i18n("All supported files %1", u"(%1)"_s.arg(filters.join(u' '))));
        }
        const QStringList fileNames = QFileDialog::getOpenFileNames(this, i18nc("@title:window", "Select File"), {}, filterFiles.join(u";;"_s));
        if (!fileNames.isEmpty()) {
            for (const auto &f : fileNames) {
                mTextLineEditAttachmentWidget->addAttachment(f);
            }
        }
    });

    mTextAutoGenerateToolsWidget->setObjectName(u"mTextAutoGenerateToolsWidget"_s);
    mainLayout->addWidget(mTextAutoGenerateToolsWidget);

    mThinkingLevel->setObjectName(u"mThinkingLevel"_s);
    mainLayout->addWidget(mThinkingLevel);
    mThinkingLevel->setThinkingLevels({});
    connect(mThinkingLevel, &TextAutoGenerateTextThinkingLevelComboBox::activated, this, [this]() {
        if (auto *plugin = mManager->textAutoGeneratePlugin()) {
            plugin->setThinkingLevel(mThinkingLevel->thinkingLevel());
        }
    });

    mainLayout->addStretch(1);

    mSpeechToTextButton->setObjectName(u"mSpeechToTextButton"_s);
    // Not in mButtonsWidget: recording can be stopped during an answer
    bottomLayout->addWidget(mSpeechToTextButton);
    mSpeechToTextButton->setVisible(TextAutogenerateTextGlobalConfig::self()->enableSpeechToText());
    connect(mSpeechToTextButton, &TextSpeechToText::SpeechToTextToolButtonWidget::textAvailable, this, [this](const QString &text) {
        mTextAutoGenerateTextLineEdit->insertPlainText(text);
    });

    mSendMessage->setObjectName(u"mSendMessage"_s);
    bottomLayout->addWidget(mSendMessage);

    connect(mTextAutoGenerateTextLineEdit, &TextAutoGenerateTextLineEdit::sendMessage, this, &TextAutoGenerateTextLineEditWidget::sendMessage);
    connect(mTextAutoGenerateTextLineEdit, &TextAutoGenerateTextLineEdit::textChanged, this, &TextAutoGenerateTextLineEditWidget::updateSendButton);
    connect(mSendMessage, &QToolButton::clicked, this, [this]() {
        mTextAutoGenerateTextLineEdit->setFocus();
        if (mInProgress) {
            mManager->cancelRequest(displayedChatId());
        } else {
            sendMessage();
        }
    });
    updateSendButton();
    connect(mTextAutoGenerateTextLineEdit, &TextAutoGenerateTextLineEdit::keyPressed, this, &TextAutoGenerateTextLineEditWidget::keyPressed);
    if (mManager) {
        connect(mManager, &TextAutoGenerateText::TextAutoGenerateManager::showArchiveChanged, this, &TextAutoGenerateTextLineEditWidget::updateEnableState);
        connect(mManager, &TextAutoGenerateText::TextAutoGenerateManager::chatInProgressChanged, this, &TextAutoGenerateTextLineEditWidget::updateEnableState);
        connect(mManager,
                &TextAutoGenerateText::TextAutoGenerateManager::chatInProgressStatusChanged,
                this,
                &TextAutoGenerateTextLineEditWidget::updateEnableState);
        connect(mManager, &TextAutoGenerateText::TextAutoGenerateManager::currentChatIdChanged, this, &TextAutoGenerateTextLineEditWidget::updateEnableState);
        connect(mManager,
                &TextAutoGenerateText::TextAutoGenerateManager::currentModelChanged,
                this,
                &TextAutoGenerateTextLineEditWidget::slotCurrentModelChanged);
        connect(mManager, &TextAutoGenerateText::TextAutoGenerateManager::pluginConfigChanged, this, &TextAutoGenerateTextLineEditWidget::updateThinkingLevels);
        // Models are loaded asynchronously: currentModelChanged isn't emitted at startup
        connect(mManager,
                &TextAutoGenerateText::TextAutoGenerateManager::pluginsInitializedDone,
                this,
                &TextAutoGenerateTextLineEditWidget::slotCurrentModelChanged);

        connect(mManager, &TextAutoGenerateManager::discussionListIsEmpty, this, [this](bool state) {
            setEnabled(!state);
        });
        updateInProgress();
    }
}

TextAutoGenerateTextLineEditWidget::~TextAutoGenerateTextLineEditWidget()
{
    // Destroying the spell checking highlighter emits textChanged
    disconnect(mTextAutoGenerateTextLineEdit, nullptr, this, nullptr);
}

void TextAutoGenerateTextLineEditWidget::updateAttachmentButton(bool state)
{
    mAttachFile->setEnabled(state);
}

QByteArray TextAutoGenerateTextLineEditWidget::displayedChatId() const
{
    return mChatId.isEmpty() ? mManager->currentChatId() : mChatId;
}

void TextAutoGenerateTextLineEditWidget::updateInProgress()
{
    const QByteArray chatId = displayedChatId();
    mInProgress = !chatId.isEmpty() && mManager->chatInProgress(chatId);
    if (mInProgress) {
        // Otherwise disabling them can move the focus to the stop button
        moveFocusToEditor(mTextLineEditAttachmentWidget);
        moveFocusToEditor(mButtonsWidget);
    }
    // The next message can be typed during the answer, and the send button stops it
    mTextLineEditAttachmentWidget->setEnabled(!mInProgress);
    mButtonsWidget->setEnabled(!mInProgress);
    updateSendButton();
}

void TextAutoGenerateTextLineEditWidget::moveFocusToEditor(const QWidget *from)
{
    const QWidget *focused = window()->focusWidget();
    if (focused && (focused == from || from->isAncestorOf(focused))) {
        mTextAutoGenerateTextLineEdit->setFocus();
    }
}

void TextAutoGenerateTextLineEditWidget::updateEnableState()
{
    updateInProgress();
    // A widget bound to a given chat (quick ask) doesn't depend on the main window state
    setEnabled(!mChatId.isEmpty() || (!mManager->showArchived() && !mManager->textAutoGenerateChatsModel()->isEmpty()));
}

void TextAutoGenerateTextLineEditWidget::updateSendButton()
{
    mSendMessage->setMode(mInProgress ? TextAutoGenerateTextSendButton::Mode::Stop : TextAutoGenerateTextSendButton::Mode::Send);
    const bool enabled = mInProgress || !mTextAutoGenerateTextLineEdit->text().trimmed().isEmpty();
    if (!enabled) {
        moveFocusToEditor(mSendMessage);
    }
    mSendMessage->setEnabled(enabled);
}

void TextAutoGenerateTextLineEditWidget::sendMessage()
{
    if (mInProgress) {
        return;
    }
    const QString str = mTextAutoGenerateTextLineEdit->text().trimmed();
    if (str.isEmpty()) {
        return;
    }
    // The selected tools are kept for models which support them
    const QList<QByteArray> tools = hasToolsSupport() ? mTextAutoGenerateToolsWidget->generateListOfActiveTools() : QList<QByteArray>{};
    Q_EMIT editingFinished(str, mUuid, tools, mTextLineEditAttachmentWidget->attachmentElementInfoList());
    clearLineEdit();
}

void TextAutoGenerateTextLineEditWidget::sendPrompt(const QString &prompt)
{
    if (mInProgress || !isEnabled()) {
        return;
    }
    const QString str = prompt.trimmed();
    if (str.isEmpty()) {
        return;
    }
    const QList<QByteArray> tools = hasToolsSupport() ? activatedTools() : QList<QByteArray>{};
    Q_EMIT editingFinished(str, {}, tools, {});
}

bool TextAutoGenerateTextLineEditWidget::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == mTextAutoGenerateTextLineEdit && (event->type() == QEvent::FocusIn || event->type() == QEvent::FocusOut)) {
        update();
    }
    return QWidget::eventFilter(watched, event);
}

void TextAutoGenerateTextLineEditWidget::paintEvent([[maybe_unused]] QPaintEvent *event)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const bool focused = mTextAutoGenerateTextLineEdit->hasFocus();
    QColor borderColor = palette().color(focused ? QPalette::Highlight : QPalette::Text);
    if (!focused) {
        borderColor.setAlpha(70);
    }
    const int penWidth = focused ? 2 : 1;
    painter.setPen(QPen(borderColor, penWidth));
    painter.setBrush(palette().base());
    // The pen is centered on the outline
    const qreal margin = frameMargin + penWidth / 2.0;
    painter.drawRoundedRect(QRectF(rect()).adjusted(margin, margin, -margin, -margin), frameRadius, frameRadius);
}

void TextAutoGenerateTextLineEditWidget::clearLineEdit()
{
    mTextAutoGenerateTextLineEdit->clear();
    mUuid.clear();
    mTextLineEditAttachmentWidget->clear();
}

QString TextAutoGenerateTextLineEditWidget::text() const
{
    return mTextAutoGenerateTextLineEdit->text();
}

void TextAutoGenerateTextLineEditWidget::setText(const QString &str)
{
    mTextAutoGenerateTextLineEdit->setText(str);
}

QByteArray TextAutoGenerateTextLineEditWidget::uuid() const
{
    return mUuid;
}

void TextAutoGenerateTextLineEditWidget::setUuid(const QByteArray &newUuid)
{
    mUuid = newUuid;
}

QByteArray TextAutoGenerateTextLineEditWidget::chatId() const
{
    return mChatId;
}

void TextAutoGenerateTextLineEditWidget::setChatId(const QByteArray &newChatId)
{
    if (mChatId != newChatId) {
        mChatId = newChatId;
        updateEnableState();
    }
}

void TextAutoGenerateTextLineEditWidget::setActivatedTools(const QList<QByteArray> &lst)
{
    mTextAutoGenerateToolsWidget->setActivatedTools(lst);
}

void TextAutoGenerateTextLineEditWidget::setDefaultActivatedTools()
{
    mTextAutoGenerateToolsWidget->setDefaultActivatedTools();
}

QList<QByteArray> TextAutoGenerateTextLineEditWidget::activatedTools() const
{
    return mTextAutoGenerateToolsWidget->generateListOfActiveTools();
}

void TextAutoGenerateTextLineEditWidget::prepareMessage(const QString &str, const QStringList &attachments, const QList<QByteArray> &tools)
{
    clearLineEdit();
    setText(str);
    mTextLineEditAttachmentWidget->addAttachments(attachments);
    if (tools.isEmpty()) {
        setDefaultActivatedTools();
    } else {
        setActivatedTools(tools);
    }
}

bool TextAutoGenerateTextLineEditWidget::hasToolsSupport() const
{
    const auto *plugin = mManager ? mManager->textAutoGeneratePlugin() : nullptr;
    return plugin && plugin->hasToolsSupport();
}

void TextAutoGenerateTextLineEditWidget::slotCurrentModelChanged()
{
    const auto *plugin = mManager->textAutoGeneratePlugin();
    mTextAutoGenerateToolsWidget->setEnabled(hasToolsSupport());
    updateAttachmentButton(plugin && (plugin->hasVisionSupport() || plugin->hasOcrSupport() || plugin->hasAudioSupport()));
    updateThinkingLevels();
}

void TextAutoGenerateTextLineEditWidget::updateThinkingLevels()
{
    const auto plugin = mManager->textAutoGeneratePlugin();
    if (!plugin) {
        mThinkingLevel->setThinkingLevels({});
        return;
    }
    mThinkingLevel->setThinkingLevels(plugin->thinkingLevels());
    mThinkingLevel->setThinkingLevel(plugin->thinkingLevel());
}

#include "moc_textautogeneratetextlineeditwidget.cpp"
