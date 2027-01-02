/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "textautogenerateconfiguremcpserversdialog.h"
#include "widgets/configure/textautogeneratetextconfiguremcpserverswidget.h"
#include <KLocalizedString>
#include <QDialogButtonBox>
#include <QVBoxLayout>
#include <TextAddonsWidgets/LoadDialogSizeUtils>
using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateText;
namespace
{
constexpr auto myTextAutoGenerateConfigureMcpServersDialogGroupName = "TextAutoGenerateConfigureMcpServersDialog"_L1;
}
TextAutoGenerateConfigureMcpServersDialog::TextAutoGenerateConfigureMcpServersDialog(TextAutoGenerateText::TextAutoGenerateManager *manager, QWidget *parent)
    : QDialog(parent)
    , mConfigureMcpServersWidget(new TextAutoGenerateTextConfigureMcpServersWidget(manager, this))
{
    setWindowTitle(i18nc("@title:window", "Configure MCP Servers"));
    auto mainLayout = new QVBoxLayout(this);
    mainLayout->setObjectName(u"mainLayout"_s);

    mConfigureMcpServersWidget->setObjectName(u"mConfigureMcpServersWidget"_s);
    mainLayout->addWidget(mConfigureMcpServersWidget);

    auto button = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    button->setObjectName(u"button"_s);
    mainLayout->addWidget(button);
    connect(button, &QDialogButtonBox::rejected, this, &TextAutoGenerateConfigureMcpServersDialog::reject);
    connect(button, &QDialogButtonBox::accepted, this, &TextAutoGenerateConfigureMcpServersDialog::accept);

    TextAddonsWidgets::LoadDialogSizeUtils::manageDialogSize(this, myTextAutoGenerateConfigureMcpServersDialogGroupName, QSize(600, 500));
}

TextAutoGenerateConfigureMcpServersDialog::~TextAutoGenerateConfigureMcpServersDialog() = default;

void TextAutoGenerateConfigureMcpServersDialog::accept()
{
    mConfigureMcpServersWidget->save();
    QDialog::accept();
}

#include "moc_textautogenerateconfiguremcpserversdialog.cpp"
