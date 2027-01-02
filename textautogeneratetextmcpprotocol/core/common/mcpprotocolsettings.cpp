/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "mcpprotocolsettings.h"
#include "textautogeneratetextmcpprotocol_core_debug.h"
#include <KConfigGroup>
#include <QDebug>
using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;
McpProtocolSettings::McpProtocolSettings() = default;

bool McpProtocolSettings::operator==(const McpProtocolSettings &other) const = default;

QString McpProtocolSettings::command() const
{
    return mCommand;
}

void McpProtocolSettings::setCommand(const QString &newCommand)
{
    mCommand = newCommand;
}

QString McpProtocolSettings::arguments() const
{
    return mArguments;
}

void McpProtocolSettings::setArguments(const QString &newArguments)
{
    mArguments = newArguments;
}

QMap<QString, QString> McpProtocolSettings::environments() const
{
    return mEnvironments;
}

void McpProtocolSettings::setEnvironments(const QMap<QString, QString> &newEnvironments)
{
    mEnvironments = newEnvironments;
}

QUrl McpProtocolSettings::serverUrl() const
{
    return mServerUrl;
}

void McpProtocolSettings::setServerUrl(const QUrl &newServerUrl)
{
    mServerUrl = newServerUrl;
}

QDebug operator<<(QDebug d, const TextAutoGenerateTextMcpProtocolCore::McpProtocolSettings &t)
{
    d.space() << "serverUrl" << t.serverUrl();
    d.space() << "environments [";
    const auto envs = t.environments();
    for (auto it = envs.constBegin(); it != envs.constEnd(); ++it) {
        d << it.key() << ":" << "***";
        if (std::next(it) != envs.constEnd()) {
            d << ", ";
        }
    }
    d << "]";
    d.space() << "arguments" << (t.arguments().isEmpty() ? QString() : u"***"_s);
    d.space() << "command" << t.command();
    d.space() << "roots" << t.roots().join(u", "_s);
    d.space() << "useGlobalRoots" << t.useGlobalRoots();
    d.space() << "mAuthToken is empty " << t.authToken().isEmpty();
    return d;
}

void McpProtocolSettings::load(const KConfigGroup &config)
{
    mServerUrl = config.readEntry("ServerUrl", QUrl());
    mCommand = config.readEntry("Command", QString());
    mArguments = config.readEntry("Arguments", QString());
    mHeaders = config.readEntry("Headers", QStringList());
    mRoots = config.readEntry("Roots", QStringList());
    mUseGlobalRoots = config.readEntry("UseGlobalRoots", true);
    mEnvironments.clear();
    const QStringList environments = config.readEntry("Environments", QStringList());
    for (const QString &environment : environments) {
        const qsizetype index = environment.indexOf(u'=');
        if (index <= 0) {
            qCWarning(TEXTAUTOGENERATEMCPPROTOCOLCORE_LOG) << "Invalid environment entry, expected \"KEY=VALUE\": " << environment;
            continue;
        }
        mEnvironments.insert(environment.left(index), environment.mid(index + 1));
    }
}

void McpProtocolSettings::save(KConfigGroup &config) const
{
    if (!mCommand.isEmpty()) {
        config.writeEntry(u"Command"_s, mCommand);
    } else {
        config.deleteEntry(u"Command"_s);
    }
    if (!mArguments.isEmpty()) {
        config.writeEntry(u"Arguments"_s, mArguments);
    } else {
        config.deleteEntry(u"Arguments"_s);
    }
    if (!mServerUrl.isEmpty()) {
        config.writeEntry(u"ServerUrl"_s, mServerUrl);
    } else {
        config.deleteEntry(u"ServerUrl"_s);
    }
    if (!mHeaders.isEmpty()) {
        config.writeEntry(u"Headers"_s, mHeaders);
    } else {
        config.deleteEntry(u"Headers"_s);
    }
    if (!mRoots.isEmpty()) {
        config.writeEntry(u"Roots"_s, mRoots);
    } else {
        config.deleteEntry(u"Roots"_s);
    }
    if (!mUseGlobalRoots) {
        config.writeEntry(u"UseGlobalRoots"_s, false);
    } else {
        config.deleteEntry(u"UseGlobalRoots"_s);
    }
    if (!mEnvironments.isEmpty()) {
        QStringList environments;
        environments.reserve(mEnvironments.count());
        for (auto it = mEnvironments.constBegin(); it != mEnvironments.constEnd(); ++it) {
            environments.append(it.key() + u'=' + it.value());
        }
        config.writeEntry(u"Environments"_s, environments);
    } else {
        config.deleteEntry(u"Environments"_s);
    }
}

bool McpProtocolSettings::isValid() const
{
    return hasValidServerUrl() || hasValidCommand();
}

bool McpProtocolSettings::hasValidServerUrl() const
{
    return mServerUrl.isValid() && !mServerUrl.host().isEmpty() && (mServerUrl.scheme() == "http"_L1 || mServerUrl.scheme() == "https"_L1);
}

bool McpProtocolSettings::hasValidCommand() const
{
    return !mCommand.trimmed().isEmpty();
}

QStringList McpProtocolSettings::headers() const
{
    return mHeaders;
}

void McpProtocolSettings::setHeaders(const QStringList &newHeaders)
{
    mHeaders = newHeaders;
}

QStringList McpProtocolSettings::roots() const
{
    return mRoots;
}

void McpProtocolSettings::setRoots(const QStringList &newRoots)
{
    mRoots = newRoots;
}

bool McpProtocolSettings::useGlobalRoots() const
{
    return mUseGlobalRoots;
}

void McpProtocolSettings::setUseGlobalRoots(bool useGlobalRoots)
{
    mUseGlobalRoots = useGlobalRoots;
}

QByteArray McpProtocolSettings::authToken() const
{
    return mAuthToken;
}

void McpProtocolSettings::setAuthToken(const QByteArray &newAuthToken)
{
    mAuthToken = newAuthToken;
}
