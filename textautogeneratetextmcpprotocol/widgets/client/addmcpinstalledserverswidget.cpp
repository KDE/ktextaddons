/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "addmcpinstalledserverswidget.h"
#include "importexport/mcpinstalledservers.h"
#include <KLineEditEventHandler>
#include <KLocalizedString>
#include <QFormLayout>
#include <QLineEdit>
#include <QListWidget>
#include <QVBoxLayout>

using namespace TextAutoGenerateTextMcpProtocolWidgets;
using namespace Qt::Literals::StringLiterals;
AddMcpInstalledServersWidget::AddMcpInstalledServersWidget(QWidget *parent)
    : QWidget{parent}
    , mListWidget(new QListWidget(this))
    , mNameLineEdit(new QLineEdit(this))
{
    auto mainLayout = new QVBoxLayout(this);
    mainLayout->setObjectName(u"mainLayout"_s);
    mainLayout->setContentsMargins(QMargins{});

    mListWidget->setObjectName(u"mListWidget"_s);
    mListWidget->setSelectionMode(QAbstractItemView::SingleSelection);
    mainLayout->addWidget(mListWidget);

    auto formLayout = new QFormLayout;
    formLayout->setObjectName(u"formLayout"_s);
    formLayout->setContentsMargins(QMargins{});
    mainLayout->addLayout(formLayout);

    mNameLineEdit->setObjectName(u"mNameLineEdit"_s);
    mNameLineEdit->setClearButtonEnabled(true);
    mNameLineEdit->setEnabled(false);
    KLineEditEventHandler::catchReturnKey(mNameLineEdit);
    formLayout->addRow(i18nc("@label:textbox", "Name:"), mNameLineEdit);

    connect(mListWidget, &QListWidget::currentRowChanged, this, &AddMcpInstalledServersWidget::slotCurrentRowChanged);
    connect(mNameLineEdit, &QLineEdit::textChanged, this, &AddMcpInstalledServersWidget::updateServerChanged);
}

AddMcpInstalledServersWidget::~AddMcpInstalledServersWidget() = default;

void AddMcpInstalledServersWidget::loadInstalledServers()
{
    QList<TextAutoGenerateTextMcpProtocolCore::McpServer> servers;
    QStringList comments;
    const QList<TextAutoGenerateTextMcpProtocolCore::McpInstalledServers::InstalledServer> installedServers =
        TextAutoGenerateTextMcpProtocolCore::McpInstalledServers::installedServers();
    for (const auto &installed : installedServers) {
        servers.append(installed.server);
        comments.append(installed.comment);
    }
    setServers(servers, comments);
}

void AddMcpInstalledServersWidget::setServers(const QList<TextAutoGenerateTextMcpProtocolCore::McpServer> &servers, const QStringList &comments)
{
    mServers = servers;
    {
        const QSignalBlocker blocker(mListWidget);
        mListWidget->clear();
        for (int i = 0, total = mServers.count(); i < total; ++i) {
            const auto &server = mServers.at(i);
            auto item = new QListWidgetItem(server.icon(), server.name(), mListWidget);
            if (i < comments.count()) {
                item->setToolTip(comments.at(i));
            }
        }
    }
    slotCurrentRowChanged(mListWidget->currentRow());
}

void AddMcpInstalledServersWidget::slotCurrentRowChanged(int row)
{
    const bool hasServer = row >= 0 && row < mServers.count();
    mNameLineEdit->setEnabled(hasServer);
    // setText() emits textChanged() → updateServerChanged()
    mNameLineEdit->setText(hasServer ? mServers.at(row).name() : QString());
    updateServerChanged();
}

void AddMcpInstalledServersWidget::updateServerChanged()
{
    Q_EMIT serverChanged(server().isValid());
}

TextAutoGenerateTextMcpProtocolCore::McpServer AddMcpInstalledServersWidget::server() const
{
    const int row = mListWidget->currentRow();
    if (row < 0 || row >= mServers.count()) {
        return {};
    }
    TextAutoGenerateTextMcpProtocolCore::McpServer server = mServers.at(row);
    server.setName(mNameLineEdit->text().trimmed());
    return server;
}

#include "moc_addmcpinstalledserverswidget.cpp"
