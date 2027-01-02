/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "textautogeneratetextpromptmodel.h"
#include "textautogeneratetextcore_debug.h"
#include <QIcon>

using namespace TextAutoGenerateText;
TextAutoGenerateTextPromptModel::TextAutoGenerateTextPromptModel(QObject *parent)
    : QAbstractListModel{parent}
{
}

TextAutoGenerateTextPromptModel::~TextAutoGenerateTextPromptModel() = default;

int TextAutoGenerateTextPromptModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return 0; // flat model
    }
    return mPrompts.count();
}

QVariant TextAutoGenerateTextPromptModel::data(const QModelIndex &index, int role) const
{
    const int row = index.row();
    if (row < 0 || row >= mPrompts.count()) {
        qCWarning(TEXTAUTOGENERATETEXT_CORE_LOG) << "Invalid index:" << row;
        return {};
    }
    const auto &prompt = mPrompts[row];
    switch (role) {
    case Qt::DisplayRole:
    case Name:
        return prompt.name();
    case Qt::DecorationRole:
        if (const QString iconName = prompt.iconName(); !iconName.isEmpty()) {
            return QIcon::fromTheme(iconName);
        }
        break;
    case Qt::ToolTipRole:
    case Description:
        return prompt.description();
    case PromptText:
        return prompt.text();
    case Enabled:
        return prompt.enabled();
    case Identifier:
        return prompt.identifier();
    case Category:
        return QVariant::fromValue(prompt.category());
    case Prompt:
        return QVariant::fromValue(prompt);
    default:
        break;
    }
    return {};
}

QList<TextAutoGeneratePrompt> TextAutoGenerateTextPromptModel::prompts() const
{
    return mPrompts;
}

void TextAutoGenerateTextPromptModel::setPrompt(const QList<TextAutoGeneratePrompt> &newPrompt)
{
    beginResetModel();
    mPrompts = newPrompt;
    endResetModel();
}

int TextAutoGenerateTextPromptModel::indexFromIdentifier(const QByteArray &identifier) const
{
    if (identifier.isEmpty()) {
        return -1;
    }
    const auto matchesIdentifier = [&](const TextAutoGeneratePrompt &prompt) {
        return prompt.identifier() == identifier;
    };
    const auto promptIt = std::find_if(mPrompts.constBegin(), mPrompts.constEnd(), matchesIdentifier);
    if (promptIt == mPrompts.constEnd()) {
        return -1;
    }
    return std::distance(mPrompts.constBegin(), promptIt);
}

void TextAutoGenerateTextPromptModel::updatePrompt(const TextAutoGeneratePrompt &prompt)
{
    const int i = indexFromIdentifier(prompt.identifier());
    if (i == -1) {
        qCWarning(TEXTAUTOGENERATETEXT_CORE_LOG) << "Unable to find prompt with identifier:" << prompt.identifier();
        return;
    }
    mPrompts[i] = prompt;
    const QModelIndex idx = index(i, 0);
    Q_EMIT dataChanged(idx, idx);
}

void TextAutoGenerateTextPromptModel::addPrompt(const TextAutoGeneratePrompt &newPrompt)
{
    beginInsertRows(QModelIndex(), mPrompts.count(), mPrompts.count());
    mPrompts.append(newPrompt);
    endInsertRows();
}

void TextAutoGenerateTextPromptModel::removePrompt(const QByteArray &uuid)
{
    const int i = indexFromIdentifier(uuid);
    if (i != -1) {
        beginRemoveRows(QModelIndex(), i, i);
        mPrompts.removeAt(i);
        endRemoveRows();
    }
}

#include "moc_textautogeneratetextpromptmodel.cpp"
