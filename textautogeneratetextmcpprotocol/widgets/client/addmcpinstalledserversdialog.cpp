/*
  SPDX-FileCopyrightText: 2026 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "addmcpinstalledserversdialog.h"
#include "addmcpinstalledserverswidget.h"
#include <KLocalizedString>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <TextAddonsWidgets/LoadDialogSizeUtils>
#include <TextAutoGenerateTextMcpProtocolCore/McpServer>

namespace
{
const char myAddMcpInstalledServersDialogGroupName[] = "AddMcpInstalledServersDialog";
}
using namespace TextAutoGenerateTextMcpProtocolWidgets;
using namespace Qt::Literals::StringLiterals;
AddMcpInstalledServersDialog::AddMcpInstalledServersDialog(QWidget *parent)
    : QDialog(parent)
    , mAddMcpInstalledServersWidget(new AddMcpInstalledServersWidget(this))
{
    setWindowTitle(i18nc("@title:window", "Add Server from Installed Servers"));

    auto mainLayout = new QVBoxLayout(this);
    mainLayout->setObjectName(u"mainLayout"_s);
    mAddMcpInstalledServersWidget->setObjectName(u"mAddMcpInstalledServersWidget"_s);
    mainLayout->addWidget(mAddMcpInstalledServersWidget);
    auto button = new QDialogButtonBox(QDialogButtonBox::Cancel | QDialogButtonBox::Ok, this);
    button->setObjectName(u"button"_s);
    mainLayout->addWidget(button);
    auto buttonOk = button->button(QDialogButtonBox::Ok);
    buttonOk->setEnabled(false);
    connect(button, &QDialogButtonBox::rejected, this, &AddMcpInstalledServersDialog::reject);
    connect(button, &QDialogButtonBox::accepted, this, &AddMcpInstalledServersDialog::accept);
    connect(mAddMcpInstalledServersWidget, &AddMcpInstalledServersWidget::serverChanged, buttonOk, &QPushButton::setEnabled);
    mAddMcpInstalledServersWidget->loadInstalledServers();
    TextAddonsWidgets::LoadDialogSizeUtils::manageDialogSize(this, QLatin1StringView(myAddMcpInstalledServersDialogGroupName), QSize(500, 400));
}

AddMcpInstalledServersDialog::~AddMcpInstalledServersDialog() = default;

TextAutoGenerateTextMcpProtocolCore::McpServer AddMcpInstalledServersDialog::server() const
{
    return mAddMcpInstalledServersWidget->server();
}

#include "moc_addmcpinstalledserversdialog.cpp"
