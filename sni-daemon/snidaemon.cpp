/*
 * Copyright (C) 2019 Tianjin KYLIN Information Technology Co., Ltd.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU  Lesser General Public License as published by
 * the Free Software Foundation; either version 2.1, or (at your option)
 * any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, see <http://www.gnu.org/licenses/&gt;.
 *
 */

#include "snidaemon.h"
#include "statusnotifieritem_interface.h"
SniDaemon::SniDaemon()
{
    qDBusRegisterMetaType<UintList>();
    QDBusConnection dbus = QDBusConnection::sessionBus();
    dbus.registerObject(QStringLiteral("/StatusNotifierWatcher"),"org.kde.StatusNotifierWatcher",this,QDBusConnection::ExportAllContents);
    dbus.registerService(QStringLiteral("org.kde.StatusNotifierWatcher"));

    m_serviceWatcher = new QDBusServiceWatcher(this);
    m_serviceWatcher->setConnection(dbus);
    m_serviceWatcher->setWatchMode(QDBusServiceWatcher::WatchForUnregistration);

    connect(m_serviceWatcher, &QDBusServiceWatcher::serviceUnregistered, this, &SniDaemon::serviceUnregistered);

}

SniDaemon::~SniDaemon()
{
    QDBusConnection dbus = QDBusConnection::sessionBus();
    dbus.unregisterService(QStringLiteral("org.kde.StatusNotifierWatcher"));
}

void SniDaemon::serviceUnregistered(const QString& name)
{
    qDebug()<<"Service "<< name << "unregistered";
    m_serviceWatcher->removeWatchedService(name);

    QString match = name + QLatin1Char('/');
    for(const QString &servicePath : m_registeredServices.keys()) {
        if(servicePath.startsWith(match)) {
            QString pid = m_registeredServices.take(servicePath);
            Q_EMIT StatusNotifierItemUnregistered(servicePath);
            if(!m_registeredServices.values().contains(pid) && pid.toUInt() > 0) {
                Q_EMIT StatusNotifierItemUnregistered(pid.toUInt());
            }
        }
    }

    if (m_statusNotifierHostServices.contains(name)) {
        m_statusNotifierHostServices.remove(name);
        Q_EMIT StatusNotifierHostUnregistered();
    }
}

void SniDaemon::RegisterStatusNotifierItem(const QString &service)
{
    QString realService;
    QString path;
    int slash = service.indexOf('/');
    if (slash == 0) {
        realService = message().service();
        path = service;
    } else if (slash > 0){
        realService = service.left(slash);
        path = service.mid(slash);
    } else {
        realService = service;
        path = QStringLiteral("/StatusNotifierItem");
    }
    QString notifierItemId = realService + path;
    if (m_registeredServices.contains(notifierItemId)) {
        return;
    }
    if (QDBusConnection::sessionBus().interface()->isServiceRegistered(realService).value()) {
        org::kde::StatusNotifierItem item(realService, path, QDBusConnection::sessionBus());
        if (item.isValid()) {
            qDebug() << "Registering" << notifierItemId << "to system tray";
            m_serviceWatcher->addWatchedService(service);
            QString pid = "0";
            if (realService.contains(QStringLiteral("org.ukui.proxy.StatusNotifierItem"))) {
                QString pidStr = realService.section("-", 1, 1);
                if (!pidStr.isEmpty()) {
                    pid = pidStr;
                }
            } else {
                QDBusReply<uint> pidReply = connection().interface()->servicePid(message().service());
                if (pidReply.isValid()) {
                    pid = QString::number(pidReply.value());
                }
            }
            m_registeredServices.insert(notifierItemId, pid);
            Q_EMIT StatusNotifierItemRegistered(notifierItemId);
            if (pid.toUInt() > 0) {
                Q_EMIT StatusNotifierItemRegistered(pid.toUInt());
            }
        }
    }
}

void SniDaemon::RegisterStatusNotifierHost(const QString &service)
{
    if (service.contains(QLatin1String("org.kde.StatusNotifierHost-")) &&
        QDBusConnection::sessionBus().interface()->isServiceRegistered(service).value() &&
        !m_statusNotifierHostServices.contains(service)) {
        qDebug()<<"Registering"<<service<<"as system tray";

        m_statusNotifierHostServices.insert(service);
        m_serviceWatcher->addWatchedService(service);
        Q_EMIT StatusNotifierHostRegistered();
    }
}

QStringList SniDaemon::RegisteredStatusNotifierItems() const
{
    return m_registeredServices.keys();
}

UintList SniDaemon::RegisteredStatusNotifierItemPids() const
{
    QStringList pidList = m_registeredServices.values();
    pidList.removeDuplicates();
    pidList.removeAll("0");
    UintList pids;
    for (const QString &pid : pidList) {
        pids.append(pid.toInt());
    }
    return pids;
}

bool SniDaemon::IsStatusNotifierHostRegistered() const
{
    return !m_statusNotifierHostServices.isEmpty();
}

int SniDaemon::ProtocolVersion() const
{
    return 0;
}
