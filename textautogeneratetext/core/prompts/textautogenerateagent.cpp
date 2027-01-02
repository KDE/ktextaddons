/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "textautogenerateagent.h"
#include <KConfigGroup>
#include <QDebug>
#include <QUuid>

using namespace TextAutoGenerateText;
TextAutoGenerateAgent::TextAutoGenerateAgent() = default;

bool TextAutoGenerateAgent::operator==(const TextAutoGenerateAgent &other) const = default;

QString TextAutoGenerateAgent::name() const
{
    return mName;
}

void TextAutoGenerateAgent::setName(const QString &newName)
{
    mName = newName;
}

QString TextAutoGenerateAgent::description() const
{
    return mDescription;
}

void TextAutoGenerateAgent::setDescription(const QString &newDescription)
{
    mDescription = newDescription;
}

QByteArray TextAutoGenerateAgent::identifier() const
{
    return mIdentifier;
}

void TextAutoGenerateAgent::setIdentifier(const QByteArray &newIdentifier)
{
    mIdentifier = newIdentifier;
}

bool TextAutoGenerateAgent::isValid() const
{
    return !mIdentifier.isEmpty() && !mName.isEmpty();
}

QDebug operator<<(QDebug d, const TextAutoGenerateText::TextAutoGenerateAgent &t)
{
    d.space() << "name:" << t.name();
    d.space() << "description:" << t.description();
    d.space() << "identifier:" << t.identifier();
    d.space() << "iconName:" << t.iconName();
    return d;
}

void TextAutoGenerateAgent::save(KConfigGroup &grp) const
{
    grp.writeEntry("name", name());
    grp.writeEntry("description", description());
    grp.writeEntry("identifier", identifier());
    grp.writeEntry("iconName", iconName());
}

void TextAutoGenerateAgent::load(const KConfigGroup &grp)
{
    setName(grp.readEntry("name"));
    setDescription(grp.readEntry("description"));
    setIconName(grp.readEntry("iconName"));
    setIdentifier(grp.readEntry("identifier", QString::fromLatin1(mIdentifier)).toLatin1());
}

void TextAutoGenerateAgent::createUniqueIdentifier()
{
    mIdentifier = QUuid::createUuid().toByteArray(QUuid::Id128);
}

QString TextAutoGenerateAgent::iconName() const
{
    return mIconName;
}

void TextAutoGenerateAgent::setIconName(const QString &newIconName)
{
    mIconName = newIconName;
}
