/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "textautogeneratetoolscategorywidgettest.h"
#include "widgets/toolswidget/textautogeneratetoolscategorywidget.h"
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTest>
#include <QTreeWidget>
#include <QVBoxLayout>

QTEST_MAIN(TextAutoGenerateToolsCategoryWidgetTest)
using namespace Qt::Literals::StringLiterals;
using TextAutoGenerateText::TextAutoGenerateTextToolPlugin;
using TextAutoGenerateText::TextAutoGenerateTextToolPluginManager;
namespace
{
TextAutoGenerateTextToolPluginManager::PluginToolInfo
tool(const QString &displayName, const QByteArray &identifier, TextAutoGenerateTextToolPlugin::TextToolCategory category)
{
    TextAutoGenerateTextToolPluginManager::PluginToolInfo info;
    info.displayName = displayName;
    info.identifier = identifier;
    info.category = category;
    return info;
}

QList<TextAutoGenerateTextToolPluginManager::PluginToolInfo> tools()
{
    return {
        tool(u"Weather"_s, "weather", TextAutoGenerateTextToolPlugin::TextToolCategory::Web),
        tool(u"Read File"_s, "readfile", TextAutoGenerateTextToolPlugin::TextToolCategory::File),
        tool(u"Date"_s, "date", TextAutoGenerateTextToolPlugin::TextToolCategory::Unknown),
        tool(u"Write File"_s, "writefile", TextAutoGenerateTextToolPlugin::TextToolCategory::File),
    };
}
}

TextAutoGenerateToolsCategoryWidgetTest::TextAutoGenerateToolsCategoryWidgetTest(QObject *parent)
    : QObject{parent}
{
    QStandardPaths::setTestModeEnabled(true);
}

void TextAutoGenerateToolsCategoryWidgetTest::shouldHaveDefaultValues()
{
    const TextAutoGenerateText::TextAutoGenerateToolsCategoryWidget w;
    QVERIFY(w.checkedTools().isEmpty());
    QVERIFY(!w.hasTool("weather"));

    auto mainLayout = w.findChild<QVBoxLayout *>(u"mainLayout"_s);
    QVERIFY(mainLayout);
    QCOMPARE(mainLayout->contentsMargins(), QMargins{});

    auto mTreeWidget = w.findChild<QTreeWidget *>(u"mTreeWidget"_s);
    QVERIFY(mTreeWidget);
    QVERIFY(mTreeWidget->isHeaderHidden());
    QCOMPARE(mTreeWidget->topLevelItemCount(), 0);
}

void TextAutoGenerateToolsCategoryWidgetTest::shouldGroupToolsByCategory()
{
    // GIVEN
    TextAutoGenerateText::TextAutoGenerateToolsCategoryWidget w;

    // WHEN
    w.setTools(tools());

    // THEN
    auto mTreeWidget = w.findChild<QTreeWidget *>(u"mTreeWidget"_s);
    // Empty categories are hidden, uncategorized tools are last
    QCOMPARE(mTreeWidget->topLevelItemCount(), 3);
    const QTreeWidgetItem *files = mTreeWidget->topLevelItem(0);
    QCOMPARE(files->childCount(), 2);
    QCOMPARE(files->child(0)->text(0), u"Read File"_s);
    QCOMPARE(files->child(1)->text(0), u"Write File"_s);
    QCOMPARE(mTreeWidget->topLevelItem(1)->child(0)->text(0), u"Weather"_s);
    QCOMPARE(mTreeWidget->topLevelItem(2)->child(0)->text(0), u"Date"_s);
    QVERIFY(w.hasTool("weather"));
    QVERIFY(w.checkedTools().isEmpty());
}

void TextAutoGenerateToolsCategoryWidgetTest::shouldCheckAllToolsOfCategory()
{
    // GIVEN
    TextAutoGenerateText::TextAutoGenerateToolsCategoryWidget w;
    w.setTools(tools());
    auto mTreeWidget = w.findChild<QTreeWidget *>(u"mTreeWidget"_s);
    QSignalSpy spy(&w, &TextAutoGenerateText::TextAutoGenerateToolsCategoryWidget::checkedToolsChanged);

    // WHEN
    mTreeWidget->topLevelItem(0)->setCheckState(0, Qt::Checked);

    // THEN
    QCOMPARE(w.checkedTools(), (QList<QByteArray>{"readfile", "writefile"}));
    QVERIFY(!spy.isEmpty());

    // WHEN
    mTreeWidget->topLevelItem(0)->setCheckState(0, Qt::Unchecked);

    // THEN
    QVERIFY(w.checkedTools().isEmpty());
}

void TextAutoGenerateToolsCategoryWidgetTest::shouldShowPartiallyCheckedCategory()
{
    // GIVEN
    TextAutoGenerateText::TextAutoGenerateToolsCategoryWidget w;
    w.setTools(tools());
    auto mTreeWidget = w.findChild<QTreeWidget *>(u"mTreeWidget"_s);

    QSignalSpy spy(&w, &TextAutoGenerateText::TextAutoGenerateToolsCategoryWidget::checkedToolsChanged);

    // WHEN
    w.setCheckedTools({"writefile", "weather"});

    // THEN
    QCOMPARE(mTreeWidget->topLevelItem(0)->checkState(0), Qt::PartiallyChecked);
    QCOMPARE(mTreeWidget->topLevelItem(1)->checkState(0), Qt::Checked);
    QCOMPARE(mTreeWidget->topLevelItem(2)->checkState(0), Qt::Unchecked);
    QCOMPARE(w.checkedTools(), (QList<QByteArray>{"writefile", "weather"}));
    // Only changes made by user are signaled
    QVERIFY(spy.isEmpty());

    // WHEN
    mTreeWidget->topLevelItem(0)->child(0)->setCheckState(0, Qt::Checked);

    // THEN
    QCOMPARE(mTreeWidget->topLevelItem(0)->checkState(0), Qt::Checked);
}

void TextAutoGenerateToolsCategoryWidgetTest::shouldIgnoreUnknownTools()
{
    // GIVEN
    TextAutoGenerateText::TextAutoGenerateToolsCategoryWidget w;
    w.setTools(tools());

    // WHEN
    w.setCheckedTools({"date", "doesnotexist"});

    // THEN
    QCOMPARE(w.checkedTools(), QList<QByteArray>{"date"});
}

#include "moc_textautogeneratetoolscategorywidgettest.cpp"
