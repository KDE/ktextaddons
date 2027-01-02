/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include "mcpprotocolwidgets_private_export.h"
#include <QList>
#include <QWidget>
#include <TextAutoGenerateTextMcpProtocolCore/McpServer>
class QListWidget;
class QLineEdit;
namespace TextAutoGenerateTextMcpProtocolWidgets
{
class TEXTAUTOGENERATETEXTMCPPROTOCOLWIDGETS_TESTS_EXPORT AddMcpInstalledServersWidget : public QWidget
{
    Q_OBJECT
public:
    explicit AddMcpInstalledServersWidget(QWidget *parent = nullptr);
    ~AddMcpInstalledServersWidget() override;

    void setServers(const QList<TextAutoGenerateTextMcpProtocolCore::McpServer> &servers, const QStringList &comments = {});
    void loadInstalledServers();

    // Selected server, renamed with the name entered by the user
    [[nodiscard]] TextAutoGenerateTextMcpProtocolCore::McpServer server() const;

Q_SIGNALS:
    void serverChanged(bool valid);

private:
    TEXTAUTOGENERATETEXTMCPPROTOCOLWIDGETS_NO_EXPORT void slotCurrentRowChanged(int row);
    TEXTAUTOGENERATETEXTMCPPROTOCOLWIDGETS_NO_EXPORT void updateServerChanged();
    QList<TextAutoGenerateTextMcpProtocolCore::McpServer> mServers;
    QListWidget *const mListWidget;
    QLineEdit *const mNameLineEdit;
};
}
