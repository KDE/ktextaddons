/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "addmcpinstalledserversdialogtest.h"
#include "client/addmcpinstalledserversdialog.h"
#include "client/addmcpinstalledserverswidget.h"
#include <QDialogButtonBox>
#include <QPushButton>
#include <QStandardPaths>
#include <QTest>
#include <QVBoxLayout>
#include <TextAutoGenerateTextMcpProtocolCore/McpServer>
QTEST_MAIN(AddMcpInstalledServersDialogTest)

using namespace Qt::Literals::StringLiterals;
AddMcpInstalledServersDialogTest::AddMcpInstalledServersDialogTest(QObject *parent)
    : QObject{parent}
{
    QStandardPaths::setTestModeEnabled(true);
}

void AddMcpInstalledServersDialogTest::shouldHaveDefaultValues()
{
    const TextAutoGenerateTextMcpProtocolWidgets::AddMcpInstalledServersDialog d;
    QVERIFY(!d.windowTitle().isEmpty());
    QVERIFY(!d.server().isValid());

    auto mainLayout = d.findChild<QVBoxLayout *>(u"mainLayout"_s);
    QVERIFY(mainLayout);

    auto mAddMcpInstalledServersWidget =
        d.findChild<TextAutoGenerateTextMcpProtocolWidgets::AddMcpInstalledServersWidget *>(u"mAddMcpInstalledServersWidget"_s);
    QVERIFY(mAddMcpInstalledServersWidget);

    auto button = d.findChild<QDialogButtonBox *>(u"button"_s);
    QVERIFY(button);
    QCOMPARE(button->standardButtons(), QDialogButtonBox::Cancel | QDialogButtonBox::Ok);
    QVERIFY(!button->button(QDialogButtonBox::Ok)->isEnabled());
}
#include "moc_addmcpinstalledserversdialogtest.cpp"
