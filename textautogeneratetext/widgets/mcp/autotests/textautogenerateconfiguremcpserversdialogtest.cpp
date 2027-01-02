/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "textautogenerateconfiguremcpserversdialogtest.h"
#include "core/textautogeneratemanager.h"
#include "widgets/mcp/textautogenerateconfiguremcpserversdialog.h"
#include <QDialogButtonBox>
#include <QPushButton>
#include <QStandardPaths>
#include <QTest>
#include <QVBoxLayout>
#include <TextAutoGenerateTextMcpProtocolCore/McpServer>
#include <TextAutoGenerateTextMcpProtocolCore/McpServerManager>
#include <TextAutoGenerateTextMcpProtocolCore/McpServerModel>
QTEST_MAIN(TextAutoGenerateConfigureMcpServersDialogTest)
using namespace Qt::Literals::StringLiterals;
TextAutoGenerateConfigureMcpServersDialogTest::TextAutoGenerateConfigureMcpServersDialogTest(QObject *parent)
    : QObject{parent}
{
    QStandardPaths::setTestModeEnabled(true);
}

void TextAutoGenerateConfigureMcpServersDialogTest::shouldHaveDefaultValues()
{
    TextAutoGenerateText::TextAutoGenerateManager manager;
    const TextAutoGenerateText::TextAutoGenerateConfigureMcpServersDialog d(&manager);
    QVERIFY(!d.windowTitle().isEmpty());

    auto mainLayout = d.findChild<QVBoxLayout *>(u"mainLayout"_s, Qt::FindDirectChildrenOnly);
    QVERIFY(mainLayout);

    auto mConfigureMcpServersWidget = d.findChild<QWidget *>(u"mConfigureMcpServersWidget"_s);
    QVERIFY(mConfigureMcpServersWidget);

    auto button = d.findChild<QDialogButtonBox *>(u"button"_s);
    QVERIFY(button);
    QCOMPARE(button->standardButtons(), {QDialogButtonBox::Ok | QDialogButtonBox::Cancel});
}

void TextAutoGenerateConfigureMcpServersDialogTest::shouldSaveServersWhenAccepted_data()
{
    QTest::addColumn<QDialogButtonBox::StandardButton>("standardButton");
    QTest::addColumn<int>("serverCount");

    QTest::newRow("ok") << QDialogButtonBox::Ok << 0;
    QTest::newRow("cancel") << QDialogButtonBox::Cancel << 1;
}

void TextAutoGenerateConfigureMcpServersDialogTest::shouldSaveServersWhenAccepted()
{
    QFETCH(QDialogButtonBox::StandardButton, standardButton);
    QFETCH(int, serverCount);

    // GIVEN
    TextAutoGenerateText::TextAutoGenerateManager manager;
    auto model = manager.textAutoGenerateTextMcpServerManager()->mcpServerModel();
    TextAutoGenerateTextMcpProtocolCore::McpServer server;
    server.setName(u"my server"_s);
    server.createUniqueIdentifier();
    model->setMcpServers({server});
    TextAutoGenerateText::TextAutoGenerateConfigureMcpServersDialog d(&manager);
    auto editedModel = d.findChild<TextAutoGenerateTextMcpProtocolCore::McpServerModel *>();
    QVERIFY(editedModel);
    QCOMPARE(editedModel->rowCount(), 1);

    // WHEN
    editedModel->setMcpServers({});
    d.findChild<QDialogButtonBox *>(u"button"_s)->button(standardButton)->click();

    // THEN
    QCOMPARE(model->rowCount(), serverCount);
}

#include "moc_textautogenerateconfiguremcpserversdialogtest.cpp"
