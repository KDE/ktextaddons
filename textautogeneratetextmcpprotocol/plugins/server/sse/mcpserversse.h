/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <QObject>
class QNetworkAccessManager;
class QNetworkReply;
class QJsonObject;
class McpServerSsePluginInterface;
class McpServerSse : public QObject
{
    Q_OBJECT
public:
    explicit McpServerSse(McpServerSsePluginInterface *interface, QObject *parent = nullptr);
    ~McpServerSse() override;

    void connection();

    void send(const QJsonObject &obj);

    void stop();

Q_SIGNALS:
    void started();
    void received(const QJsonObject &obj);
    void error(const QString &str);
    void finished();

private:
    void slotRead(QNetworkReply *reply);
    QNetworkAccessManager *const mNetworkAccessManager;
    QNetworkReply *mReply = nullptr;
    McpServerSsePluginInterface *const mInterface;
};
