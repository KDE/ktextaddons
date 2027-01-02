/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "textautogeneratetoolscategorywidget.h"
#include <KLocalizedString>
#include <QHeaderView>
#include <QTreeWidget>
#include <QVBoxLayout>

using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateText;
namespace
{
constexpr int identifierRole = Qt::UserRole + 1;
using Category = TextAutoGenerateTextToolPlugin::TextToolCategory;
// Unknown is shown last, as "Other"
constexpr Category categories[] = {Category::File, Category::System, Category::Web, Category::Pim, Category::Unknown};

QString categoryName(Category category)
{
    switch (category) {
    case Category::File:
        return i18nc("@item:inlistbox tool category", "Files");
    case Category::System:
        return i18nc("@item:inlistbox tool category", "System");
    case Category::Web:
        return i18nc("@item:inlistbox tool category", "Web");
    case Category::Pim:
        return i18nc("@item:inlistbox tool category", "PIM");
    case Category::Unknown:
        break;
    }
    return i18nc("@item:inlistbox tool category", "Other");
}
}

TextAutoGenerateToolsCategoryWidget::TextAutoGenerateToolsCategoryWidget(QWidget *parent)
    : QWidget{parent}
    , mTreeWidget(new QTreeWidget(this))
{
    auto mainLayout = new QVBoxLayout(this);
    mainLayout->setObjectName(u"mainLayout"_s);
    mainLayout->setContentsMargins({});

    mTreeWidget->setObjectName(u"mTreeWidget"_s);
    mTreeWidget->setHeaderHidden(true);
    mTreeWidget->setRootIsDecorated(false);
    mTreeWidget->setItemsExpandable(false);
    mTreeWidget->setFrameShape(QFrame::NoFrame);
    mTreeWidget->header()->setStretchLastSection(false);
    // Menu shows all tools without scrollbar
    mTreeWidget->setSizeAdjustPolicy(QAbstractScrollArea::AdjustToContents);
    mTreeWidget->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    mTreeWidget->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    mainLayout->addWidget(mTreeWidget);

    connect(mTreeWidget, &QTreeWidget::itemChanged, this, [this](QTreeWidgetItem *item) {
        // Category items change with their tools
        if (!mUpdating && item->parent()) {
            Q_EMIT checkedToolsChanged();
        }
    });
}

TextAutoGenerateToolsCategoryWidget::~TextAutoGenerateToolsCategoryWidget() = default;

void TextAutoGenerateToolsCategoryWidget::setTools(const QList<TextAutoGenerateTextToolPluginManager::PluginToolInfo> &tools)
{
    mUpdating = true;
    mTreeWidget->clear();
    for (const Category category : categories) {
        QTreeWidgetItem *categoryItem = nullptr;
        for (const auto &info : tools) {
            if (info.category != category) {
                continue;
            }
            if (!categoryItem) {
                categoryItem = new QTreeWidgetItem(mTreeWidget, {categoryName(category)});
                categoryItem->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable | Qt::ItemIsAutoTristate);
                QFont f = categoryItem->font(0);
                f.setBold(true);
                categoryItem->setFont(0, f);
            }
            auto item = new QTreeWidgetItem(categoryItem, {info.displayName});
            item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable);
            item->setCheckState(0, Qt::Unchecked);
            item->setToolTip(0, info.description);
            item->setData(0, identifierRole, info.identifier);
            if (!info.iconName.isEmpty()) {
                item->setIcon(0, QIcon::fromTheme(info.iconName));
            }
        }
    }
    mTreeWidget->expandAll();
    mTreeWidget->resizeColumnToContents(0);
    mUpdating = false;
}

QList<QTreeWidgetItem *> TextAutoGenerateToolsCategoryWidget::toolItems() const
{
    QList<QTreeWidgetItem *> items;
    for (int i = 0; i < mTreeWidget->topLevelItemCount(); ++i) {
        const QTreeWidgetItem *categoryItem = mTreeWidget->topLevelItem(i);
        for (int j = 0; j < categoryItem->childCount(); ++j) {
            items.append(categoryItem->child(j));
        }
    }
    return items;
}

bool TextAutoGenerateToolsCategoryWidget::hasTool(const QByteArray &identifier) const
{
    const auto items = toolItems();
    return std::any_of(items.cbegin(), items.cend(), [&identifier](const QTreeWidgetItem *item) {
        return item->data(0, identifierRole).toByteArray() == identifier;
    });
}

QList<QByteArray> TextAutoGenerateToolsCategoryWidget::checkedTools() const
{
    QList<QByteArray> identifiers;
    const auto items = toolItems();
    for (const QTreeWidgetItem *item : items) {
        if (item->checkState(0) == Qt::Checked) {
            identifiers.append(item->data(0, identifierRole).toByteArray());
        }
    }
    return identifiers;
}

QList<QString> TextAutoGenerateToolsCategoryWidget::checkedToolsName() const
{
    QStringList names;
    const auto items = toolItems();
    for (const QTreeWidgetItem *item : items) {
        if (item->checkState(0) == Qt::Checked) {
            names.append(item->text(0));
        }
    }
    return names;
}

void TextAutoGenerateToolsCategoryWidget::setCheckedTools(const QList<QByteArray> &identifiers)
{
    mUpdating = true;
    const auto items = toolItems();
    for (QTreeWidgetItem *item : items) {
        item->setCheckState(0, identifiers.contains(item->data(0, identifierRole).toByteArray()) ? Qt::Checked : Qt::Unchecked);
    }
    mUpdating = false;
}

#include "moc_textautogeneratetoolscategorywidget.cpp"
