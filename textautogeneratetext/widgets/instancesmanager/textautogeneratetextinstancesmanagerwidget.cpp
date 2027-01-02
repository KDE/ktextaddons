/*
  SPDX-FileCopyrightText: 2025-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "textautogeneratetextinstancesmanagerwidget.h"
#include "core/textautogeneratetextutils.h"
#include "textautogeneratetextinstance.h"

#include "core/models/textautogeneratetextinstancemodel.h"
#include "core/textautogenerateengineloader.h"
#include "core/textautogeneratetextinstancesmanager.h"
#include "textautogenerateaddinstancedialog.h"
#include "textautogeneratetextinstancesmanagerlistview.h"
#include "textautogeneratetextwidget_debug.h"
#include <KLineEditEventHandler>
#include <KLocalizedString>
#include <QLineEdit>
#include <QToolButton>
#include <QVBoxLayout>
#include <TextAutoGenerateText/TextAutoGenerateManager>
#include <TextAutoGenerateText/TextAutoGenerateTextPlugin>
#include <TextAutoGenerateText/TextAutoGenerateTextPluginConfigure>

using namespace TextAutoGenerateText;
using namespace Qt::Literals::StringLiterals;
TextAutoGenerateTextInstancesManagerWidget::TextAutoGenerateTextInstancesManagerWidget(TextAutoGenerateText::TextAutoGenerateManager *manager, QWidget *parent)
    : QWidget{parent}
    , mInstancesManagerListView(new TextAutoGenerateTextInstancesManagerListView(manager, this))
    , mSearchLineEdit(new QLineEdit(this))
    , mManager(manager)
{
    auto mainLayout = new QVBoxLayout(this);
    mainLayout->setObjectName(u"mainLayout"_s);
    mainLayout->setContentsMargins(QMargins{});
    mainLayout->setSpacing(0);

    auto hboxLayout = new QHBoxLayout;
    hboxLayout->setContentsMargins({});
    hboxLayout->setObjectName(u"hboxLayout"_s);

    mainLayout->addLayout(hboxLayout);

    mSearchLineEdit->setObjectName(u"mSearchLineEdit"_s);
    hboxLayout->addWidget(mSearchLineEdit);
    mSearchLineEdit->setClearButtonEnabled(true);
    mSearchLineEdit->setPlaceholderText(i18nc("@info:placeholder", "Search…"));
    KLineEditEventHandler::catchReturnKey(mSearchLineEdit);
    connect(mSearchLineEdit, &QLineEdit::textChanged, mInstancesManagerListView, &TextAutoGenerateTextInstancesManagerListView::slotSearchChanged);

    auto addInstanceButton = new QToolButton(this);
    addInstanceButton->setObjectName(u"addInstanceButton"_s);
    addInstanceButton->setIcon(QIcon::fromTheme(u"list-add"_s));
    addInstanceButton->setToolTip(i18nc("@info:tooltip", "Add Instance…"));
    addInstanceButton->setAutoRaise(true);
    hboxLayout->addWidget(addInstanceButton);
    connect(addInstanceButton, &QToolButton::clicked, this, &TextAutoGenerateTextInstancesManagerWidget::slotAddInstance);

    connect(mInstancesManagerListView,
            &TextAutoGenerateTextInstancesManagerListView::addInstance,
            this,
            &TextAutoGenerateTextInstancesManagerWidget::slotAddInstance);
    connect(mInstancesManagerListView, &TextAutoGenerateTextInstancesManagerListView::removeInstance, this, [this](const QByteArray &uuid) {
        mManager->textAutoGenerateTextInstancesManager()->textAutoGenerateTextInstanceModel()->removeInstance(uuid);
        Q_EMIT settingsChanged();
    });
    connect(mInstancesManagerListView, &TextAutoGenerateTextInstancesManagerListView::editInstance, this, [this](const QByteArray &uuid) {
        if (auto plugin = mManager->textAutoGenerateTextInstancesManager()->textAutoGenerateTextInstanceModel()->editInstance(uuid); plugin) {
            if (auto configureDialog = qobject_cast<TextAutoGenerateText::TextAutoGenerateTextPluginConfigure *>(plugin); configureDialog) {
                configureDialog->showConfigureDialog(this);
                Q_EMIT settingsChanged();
            } else {
                qCWarning(TEXTAUTOGENERATETEXT_WIDGET_LOG) << "Plugin doesn't support configure dialog: " << uuid;
            }
        } else {
            qCWarning(TEXTAUTOGENERATETEXT_WIDGET_LOG) << " Impossible to edit instance " << uuid;
        }
    });
    connect(mInstancesManagerListView, &TextAutoGenerateTextInstancesManagerListView::markAsDefaultChanged, this, [this](const QByteArray &uuid) {
        mManager->textAutoGenerateTextInstancesManager()->textAutoGenerateTextInstanceModel()->setCurrentInstance(uuid);
        Q_EMIT settingsChanged();
    });
    mInstancesManagerListView->setObjectName(u"mInstancesManagerListView"_s);
    mainLayout->addWidget(mInstancesManagerListView);
}

TextAutoGenerateTextInstancesManagerWidget::~TextAutoGenerateTextInstancesManagerWidget() = default;

void TextAutoGenerateTextInstancesManagerWidget::save()
{
    mManager->textAutoGenerateTextInstancesManager()->saveInstances();
}

void TextAutoGenerateTextInstancesManagerWidget::slotAddInstance()
{
    TextAutoGenerateAddInstanceDialog d(mManager, this);
    d.setInstanceDisplayNames(mManager->textAutoGenerateTextInstancesManager()->instanceDisplayNames());
    if (d.exec()) {
        const TextAutoGenerateTextClient::SupportedServer server = d.selectedInstanceType();
        // qDebug() << " selectedInstanceType:" << server;
        auto client = mManager->textAutoGenerateTextInstancesManager()->textAutoGenerateEngineLoader()->searchTextAutoGenerateTextClient(server.pluginName);
        if (!client) {
            qCWarning(TEXTAUTOGENERATETEXT_WIDGET_LOG) << " Impossible to create client " << server.pluginName;
        } else {
            auto instance = new TextAutoGenerateTextInstance;
            instance->setPluginName(server.pluginName);
            instance->setPluginIdentifier(server.identifier);
            instance->setInstanceUuid(TextAutoGenerateTextUtils::generateUUid());
            instance->setEnabled(true);
            auto plugin = client->createTextAutoGeneratePlugin(mManager, instance);
            plugin->setDisplayName(d.instanceName());
            instance->setPlugin(plugin);
            mManager->textAutoGenerateTextInstancesManager()->addInstance(instance);
            Q_EMIT settingsChanged();
        }
    }
}
#include "moc_textautogeneratetextinstancesmanagerwidget.cpp"
