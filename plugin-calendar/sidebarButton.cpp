/*
* Copyright (C) 2024, KylinSoft Co., Ltd.
*
* This program is free software; you can redistribute it and/or modify
* it under the terms of the GNU General Public License as published by
* the Free Software Foundation; either version 3, or (at your option)
* any later version.
*
* This program is distributed in the hope that it will be useful,
* but WITHOUT ANY WARRANTY; without even the implied warranty of
* MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
* GNU General Public License for more details.
*
* You should have received a copy of the GNU General Public License
* along with this program; if not, see <http://www.gnu.org/licenses/&gt;.
*
*/

#include "sidebarButton.h"

#include <QtDBus/QDBusInterface>
#include <QtDBus/QDBusConnection>

SidebarButton::SidebarButton(QWidget *parent) : QToolButton(parent)
{
    const QString service = "org.ukui.Sidebar";
    const QString path = "/org/ukui/Sidebar";
    const QString interface = "org.ukui.Sidebar";

    this->setIcon(QIcon::fromTheme("ukui-tool-symbolic"));
    this->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    this->setProperty("useButtonPalette", true);
    this->setAutoRaise(true);

    connect(this, &SidebarButton::clicked, this, [=] () {
        QDBusInterface sidebarIFace(service, path, interface, QDBusConnection::sessionBus(), this);
        sidebarIFace.asyncCallWithArgumentList("active", (QVariantList() << "sidebar"));
    });

    QDBusConnection::sessionBus().connect(service, path, interface, "stateChange", this,
                                          SLOT(updateSidebarIcon(QString,QVariantMap)));
}

void SidebarButton::updateSidebarIcon(const QString &module, const QVariantMap &data)
{
    if (module == QStringLiteral("sidebar")) {
        if (data.contains(QStringLiteral("unreadMsg"))) {
            int count = data.value(QStringLiteral("unreadMsg")).toInt();
            setIcon(QIcon::fromTheme(count > 0 ? "ukui-tool-box-null-symbolic" : "ukui-tool-symbolic"));
        }
    }
}

bool SidebarButton::event(QEvent *e)
{
    return QToolButton::event(e);
}
