/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "textautogenerateskill.h"
#include <KConfigGroup>
#include <QDebug>
#include <QUuid>

using namespace TextAutoGenerateText;
TextAutoGenerateSkill::TextAutoGenerateSkill() = default;

bool TextAutoGenerateSkill::operator==(const TextAutoGenerateSkill &other) const = default;

QString TextAutoGenerateSkill::name() const
{
    return mName;
}

void TextAutoGenerateSkill::setName(const QString &newName)
{
    mName = newName;
}

QString TextAutoGenerateSkill::description() const
{
    return mDescription;
}

void TextAutoGenerateSkill::setDescription(const QString &newDescription)
{
    mDescription = newDescription;
}

QString TextAutoGenerateSkill::instructions() const
{
    return mInstructions;
}

void TextAutoGenerateSkill::setInstructions(const QString &newInstructions)
{
    mInstructions = newInstructions;
}

QByteArray TextAutoGenerateSkill::identifier() const
{
    return mIdentifier;
}

void TextAutoGenerateSkill::setIdentifier(const QByteArray &newIdentifier)
{
    mIdentifier = newIdentifier;
}

bool TextAutoGenerateSkill::isValid() const
{
    return !mIdentifier.isEmpty() && !mName.isEmpty();
}

QDebug operator<<(QDebug d, const TextAutoGenerateText::TextAutoGenerateSkill &t)
{
    d.space() << "name:" << t.name();
    d.space() << "description:" << t.description();
    d.space() << "instructions:" << t.instructions();
    d.space() << "identifier:" << t.identifier();
    d.space() << "iconName:" << t.iconName();
    return d;
}

void TextAutoGenerateSkill::save(KConfigGroup &grp) const
{
    grp.writeEntry("name", name());
    grp.writeEntry("description", description());
    grp.writeEntry("instructions", instructions());
    grp.writeEntry("identifier", identifier());
    grp.writeEntry("iconName", iconName());
}

void TextAutoGenerateSkill::load(const KConfigGroup &grp)
{
    setName(grp.readEntry("name"));
    setDescription(grp.readEntry("description"));
    setIconName(grp.readEntry("iconName"));
    setIdentifier(grp.readEntry("identifier", QString::fromLatin1(mIdentifier)).toLatin1());
    setInstructions(grp.readEntry("instructions"));
}

void TextAutoGenerateSkill::createUniqueIdentifier()
{
    mIdentifier = QUuid::createUuid().toByteArray(QUuid::Id128);
}

QString TextAutoGenerateSkill::iconName() const
{
    return mIconName;
}

void TextAutoGenerateSkill::setIconName(const QString &newIconName)
{
    mIconName = newIconName;
}
