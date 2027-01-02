/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "addmcpinstalledserverswidgettest.h"
#include "client/addmcpinstalledserverswidget.h"
#include <QLineEdit>
#include <QListWidget>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTest>
#include <QVBoxLayout>
QTEST_MAIN(AddMcpInstalledServersWidgetTest)

using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;
AddMcpInstalledServersWidgetTest::AddMcpInstalledServersWidgetTest(QObject *parent)
    : QObject{parent}
{
    QStandardPaths::setTestModeEnabled(true);
}

void AddMcpInstalledServersWidgetTest::shouldHaveDefaultValues()
{
    const TextAutoGenerateTextMcpProtocolWidgets::AddMcpInstalledServersWidget w;
    QVERIFY(!w.server().isValid());

    auto mainLayout = w.findChild<QVBoxLayout *>(u"mainLayout"_s);
    QVERIFY(mainLayout);
    QCOMPARE(mainLayout->contentsMargins(), QMargins{});

    auto mListWidget = w.findChild<QListWidget *>(u"mListWidget"_s);
    QVERIFY(mListWidget);
    QCOMPARE(mListWidget->count(), 0);

    auto mNameLineEdit = w.findChild<QLineEdit *>(u"mNameLineEdit"_s);
    QVERIFY(mNameLineEdit);
    QVERIFY(mNameLineEdit->text().isEmpty());
    QVERIFY(!mNameLineEdit->isEnabled());
}

void AddMcpInstalledServersWidgetTest::shouldRenameSelectedServer()
{
    TextAutoGenerateTextMcpProtocolWidgets::AddMcpInstalledServersWidget w;
    McpServer server;
    server.createUniqueIdentifier();
    server.setName(u"Foo"_s);
    server.setTransportType(McpProtocolPlugin::TransportType::StreamableHttp);
    McpProtocolSettings settings;
    settings.setServerUrl(QUrl(u"http://127.0.0.1:8765/mcp"_s));
    server.setSettings(settings);
    QVERIFY(server.isValid());

    QSignalSpy spy(&w, &TextAutoGenerateTextMcpProtocolWidgets::AddMcpInstalledServersWidget::serverChanged);
    w.setServers({server}, {u"comment"_s});
    auto mListWidget = w.findChild<QListWidget *>(u"mListWidget"_s);
    QCOMPARE(mListWidget->count(), 1);
    QCOMPARE(mListWidget->item(0)->toolTip(), u"comment"_s);
    QVERIFY(!w.server().isValid());

    mListWidget->setCurrentRow(0);
    auto mNameLineEdit = w.findChild<QLineEdit *>(u"mNameLineEdit"_s);
    QVERIFY(mNameLineEdit->isEnabled());
    QCOMPARE(mNameLineEdit->text(), u"Foo"_s);
    QCOMPARE(w.server().name(), u"Foo"_s);
    QVERIFY(spy.last().at(0).toBool());

    mNameLineEdit->setText(u"  Bar "_s);
    QCOMPARE(w.server().name(), u"Bar"_s);
    QCOMPARE(w.server().identifier(), server.identifier());

    mNameLineEdit->clear();
    QVERIFY(!w.server().isValid());
    QVERIFY(!spy.last().at(0).toBool());
}
#include "moc_addmcpinstalledserverswidgettest.cpp"
