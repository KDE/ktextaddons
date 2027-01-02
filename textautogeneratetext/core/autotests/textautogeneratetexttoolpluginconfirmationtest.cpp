/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "textautogeneratetexttoolpluginconfirmationtest.h"
#include "core/tools/textautogeneratetexttoolpluginconfirmation.h"
#include <KConfigGroup>
#include <KSharedConfig>
#include <QStandardPaths>
#include <QTest>
#include <kconfig_version.h>
#include <memory>
#include <optional>
using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateText;
QTEST_GUILESS_MAIN(TextAutoGenerateTextToolPluginConfirmationTest)

namespace
{
constexpr auto configFileName = "textautogeneratetexttoolpluginconfirmationtestrc"_L1;

class FakeToolPlugin : public TextAutoGenerateTextToolPlugin
{
public:
    FakeToolPlugin(const QByteArray &toolNameId, TextToolRisk risk)
        : mRisk(risk)
    {
        setToolNameId(toolNameId);
    }
    [[nodiscard]] QString displayName() const override
    {
        return u"Fake tool"_s;
    }
    [[nodiscard]] QString description() const override
    {
        return u"Fake description"_s;
    }
    [[nodiscard]] int order() const override
    {
        return 0;
    }
    [[nodiscard]] TextAutoGenerateTextToolPluginJob *callTool() override
    {
        return nullptr;
    }
    [[nodiscard]] TextToolRisk risk() const override
    {
        return mRisk;
    }

private:
    const TextToolRisk mRisk;
};

class FakeToolPluginWithDetails : public FakeToolPlugin
{
public:
    using FakeToolPlugin::FakeToolPlugin;
    [[nodiscard]] QString confirmationDetails(const QList<TextAutoGenerateReply::ToolCallArgument> &arguments) const override
    {
        return u"Run %1"_s.arg(arguments.at(0).value);
    }
};

// Answers handler with \a answer and records received info
struct HandlerRecorder {
    TextAutoGenerateTextToolPluginConfirmation::ToolConfirmation answer = TextAutoGenerateTextToolPluginConfirmation::ToolConfirmation::Allow;
    int calls = 0;
    TextAutoGenerateTextToolPluginConfirmation::ToolConfirmationInfo lastInfo;
    void install(TextAutoGenerateTextToolPluginConfirmation &confirmation)
    {
        confirmation.setConfirmationHandler([this](const TextAutoGenerateTextToolPluginConfirmation::ToolConfirmationInfo &info,
                                                   const std::function<void(TextAutoGenerateTextToolPluginConfirmation::ToolConfirmation)> &answerFunc) {
            ++calls;
            lastInfo = info;
            answerFunc(answer);
        });
    }
};

std::optional<bool> confirm(TextAutoGenerateTextToolPluginConfirmation &confirmation, const TextAutoGenerateTextToolPlugin &plugin, QObject *context)
{
    std::optional<bool> result;
    confirmation.confirmToolCall("chat1"_ba, &plugin, {{.keyTool = u"command"_s, .value = u"ls"_s}}, context, [&result](bool accepted) {
        result = accepted;
    });
    return result;
}
}

TextAutoGenerateTextToolPluginConfirmationTest::TextAutoGenerateTextToolPluginConfirmationTest(QObject *parent)
    : QObject(parent)
{
    QStandardPaths::setTestModeEnabled(true);
}

void TextAutoGenerateTextToolPluginConfirmationTest::init()
{
    KConfigGroup group(KSharedConfig::openConfig(configFileName), u"ToolPluginConfirmation"_s);
    group.deleteGroup();
#if KCONFIG_VERSION >= QT_VERSION_CHECK(6, 33, 0)
    group.syncNow();
#else
    group.sync();
#endif
}

void TextAutoGenerateTextToolPluginConfirmationTest::shouldNotNeedConfirmationWithoutHandler()
{
    TextAutoGenerateTextToolPluginConfirmation confirmation;
    confirmation.setConfigFileName(configFileName);
    const FakeToolPlugin plugin("execute"_ba, TextAutoGenerateTextToolPlugin::TextToolRisk::Execute);
    QVERIFY(!confirmation.needConfirmation(&plugin));
    QObject context;
    QCOMPARE(confirm(confirmation, plugin, &context), std::optional<bool>(true));
}

void TextAutoGenerateTextToolPluginConfirmationTest::shouldNeedConfirmationDependingOnRisk()
{
    TextAutoGenerateTextToolPluginConfirmation confirmation;
    confirmation.setConfigFileName(configFileName);
    HandlerRecorder recorder;
    recorder.install(confirmation);
    QVERIFY(!confirmation.needConfirmation(nullptr));
    const FakeToolPlugin readOnly("read"_ba, TextAutoGenerateTextToolPlugin::TextToolRisk::ReadOnly);
    const FakeToolPlugin write("write"_ba, TextAutoGenerateTextToolPlugin::TextToolRisk::Write);
    const FakeToolPlugin execute("execute"_ba, TextAutoGenerateTextToolPlugin::TextToolRisk::Execute);
    QVERIFY(!confirmation.needConfirmation(&readOnly));
    QVERIFY(confirmation.needConfirmation(&write));
    QVERIFY(confirmation.needConfirmation(&execute));

    QObject context;
    QCOMPARE(confirm(confirmation, readOnly, &context), std::optional<bool>(true));
    QCOMPARE(recorder.calls, 0);
}

void TextAutoGenerateTextToolPluginConfirmationTest::shouldCallHandler()
{
    TextAutoGenerateTextToolPluginConfirmation confirmation;
    confirmation.setConfigFileName(configFileName);
    HandlerRecorder recorder;
    recorder.install(confirmation);
    const FakeToolPlugin plugin("write"_ba, TextAutoGenerateTextToolPlugin::TextToolRisk::Write);
    QObject context;
    QCOMPARE(confirm(confirmation, plugin, &context), std::optional<bool>(true));
    QCOMPARE(recorder.calls, 1);
    QCOMPARE(recorder.lastInfo.toolNameId, "write"_ba);
    QCOMPARE(recorder.lastInfo.displayName, u"Fake tool"_s);
    QCOMPARE(recorder.lastInfo.description, u"Fake description"_s);
    QCOMPARE(recorder.lastInfo.risk, TextAutoGenerateTextToolPlugin::TextToolRisk::Write);
    QCOMPARE(recorder.lastInfo.chatId, "chat1"_ba);
    QCOMPARE(recorder.lastInfo.arguments.count(), 1);
    QCOMPARE(recorder.lastInfo.arguments.at(0).keyTool, u"command"_s);
    QCOMPARE(recorder.lastInfo.arguments.at(0).value, u"ls"_s);
    QCOMPARE(recorder.lastInfo.confirmationDetails, u"command: ls"_s);
    // Allow is not stored
    QVERIFY(!confirmation.isToolAlwaysAllowed("write"_ba));
}

void TextAutoGenerateTextToolPluginConfirmationTest::shouldJoinArgumentsInDefaultConfirmationDetails()
{
    const FakeToolPlugin plugin("write"_ba, TextAutoGenerateTextToolPlugin::TextToolRisk::Write);
    QVERIFY(plugin.confirmationDetails({}).isEmpty());
    QCOMPARE(plugin.confirmationDetails({{.keyTool = u"path"_s, .value = u"/tmp/foo"_s}, {.keyTool = u"content"_s, .value = u"bar"_s}}),
             u"path: /tmp/foo\ncontent: bar"_s);
}

void TextAutoGenerateTextToolPluginConfirmationTest::shouldUsePluginConfirmationDetails()
{
    TextAutoGenerateTextToolPluginConfirmation confirmation;
    confirmation.setConfigFileName(configFileName);
    HandlerRecorder recorder;
    recorder.install(confirmation);
    const FakeToolPluginWithDetails plugin("execute"_ba, TextAutoGenerateTextToolPlugin::TextToolRisk::Execute);
    QObject context;
    QCOMPARE(confirm(confirmation, plugin, &context), std::optional<bool>(true));
    QCOMPARE(recorder.lastInfo.confirmationDetails, u"Run ls"_s);
}

void TextAutoGenerateTextToolPluginConfirmationTest::shouldDeny()
{
    TextAutoGenerateTextToolPluginConfirmation confirmation;
    confirmation.setConfigFileName(configFileName);
    HandlerRecorder recorder;
    recorder.answer = TextAutoGenerateTextToolPluginConfirmation::ToolConfirmation::Deny;
    recorder.install(confirmation);
    const FakeToolPlugin plugin("write"_ba, TextAutoGenerateTextToolPlugin::TextToolRisk::Write);
    QObject context;
    QCOMPARE(confirm(confirmation, plugin, &context), std::optional<bool>(false));
    QVERIFY(!confirmation.isToolAlwaysAllowed("write"_ba));
}

void TextAutoGenerateTextToolPluginConfirmationTest::shouldAlwaysAllowWriteTool()
{
    TextAutoGenerateTextToolPluginConfirmation confirmation;
    confirmation.setConfigFileName(configFileName);
    HandlerRecorder recorder;
    recorder.answer = TextAutoGenerateTextToolPluginConfirmation::ToolConfirmation::AlwaysAllowTool;
    recorder.install(confirmation);
    const FakeToolPlugin plugin("write"_ba, TextAutoGenerateTextToolPlugin::TextToolRisk::Write);
    QObject context;
    QCOMPARE(confirm(confirmation, plugin, &context), std::optional<bool>(true));
    QVERIFY(confirmation.isToolAlwaysAllowed("write"_ba));
    QVERIFY(!confirmation.needConfirmation(&plugin));
    // Not asked anymore
    QCOMPARE(confirm(confirmation, plugin, &context), std::optional<bool>(true));
    QCOMPARE(recorder.calls, 1);

    confirmation.setToolAlwaysAllowed("write"_ba, false);
    QVERIFY(confirmation.needConfirmation(&plugin));
    QVERIFY(confirmation.alwaysAllowedTools().isEmpty());
}

void TextAutoGenerateTextToolPluginConfirmationTest::shouldNotAlwaysAllowExecuteTool()
{
    TextAutoGenerateTextToolPluginConfirmation confirmation;
    confirmation.setConfigFileName(configFileName);
    HandlerRecorder recorder;
    recorder.answer = TextAutoGenerateTextToolPluginConfirmation::ToolConfirmation::AlwaysAllowTool;
    recorder.install(confirmation);
    const FakeToolPlugin plugin("execute"_ba, TextAutoGenerateTextToolPlugin::TextToolRisk::Execute);
    QObject context;
    QCOMPARE(confirm(confirmation, plugin, &context), std::optional<bool>(true));
    QVERIFY(!confirmation.isToolAlwaysAllowed("execute"_ba));
    // Even if stored in config, a command is always confirmed
    confirmation.setToolAlwaysAllowed("execute"_ba, true);
    QVERIFY(confirmation.needConfirmation(&plugin));
    QCOMPARE(confirm(confirmation, plugin, &context), std::optional<bool>(true));
    QCOMPARE(recorder.calls, 2);
}

void TextAutoGenerateTextToolPluginConfirmationTest::shouldNotCallCallbackWhenContextIsDestroyed()
{
    TextAutoGenerateTextToolPluginConfirmation confirmation;
    confirmation.setConfigFileName(configFileName);
    std::function<void(TextAutoGenerateTextToolPluginConfirmation::ToolConfirmation)> pendingAnswer;
    confirmation.setConfirmationHandler([&pendingAnswer](const TextAutoGenerateTextToolPluginConfirmation::ToolConfirmationInfo &,
                                                         const std::function<void(TextAutoGenerateTextToolPluginConfirmation::ToolConfirmation)> &answer) {
        pendingAnswer = answer;
    });
    const FakeToolPlugin plugin("write"_ba, TextAutoGenerateTextToolPlugin::TextToolRisk::Write);
    auto context = std::make_unique<QObject>();
    bool called = false;
    confirmation.confirmToolCall("chat1"_ba, &plugin, {}, context.get(), [&called](bool) {
        called = true;
    });
    QVERIFY(pendingAnswer);
    context.reset();
    pendingAnswer(TextAutoGenerateTextToolPluginConfirmation::ToolConfirmation::Allow);
    QVERIFY(!called);
}

#include "moc_textautogeneratetexttoolpluginconfirmationtest.cpp"
