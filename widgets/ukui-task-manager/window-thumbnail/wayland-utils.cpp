/*
 *
 *  * Copyright (C) 2023, KylinSoft Co., Ltd.
 *  *
 *  * This program is free software: you can redistribute it and/or modify
 *  * it under the terms of the GNU General Public License as published by
 *  * the Free Software Foundation, either version 3 of the License, or
 *  * (at your option) any later version.
 *  *
 *  * This program is distributed in the hope that it will be useful,
 *  * but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  * GNU General Public License for more details.
 *  *
 *  * You should have received a copy of the GNU General Public License
 *  * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 *  *
 *  * Authors: iaom <zhangpengfei@kylinos.cn>
 *
 */
#include "wayland-utils.h"

#include <QDebug>

WaylandUtils::WaylandUtils(QObject *parent) : QObject(parent)
{
    m_connection = KWayland::Client::ConnectionThread::fromApplication(this);

    if (!m_connection) {
        return;
    }

    m_registry = new KWayland::Client::Registry(this);
    m_registry->create(m_connection);
    QObject::connect(m_registry, &KWayland::Client::Registry::plasmaWindowManagementAnnounced,
                     [this](quint32 name, quint32 version) {
                         m_windowManagement = m_registry->createPlasmaWindowManagement(name, version, this);
                         connect(m_windowManagement, &KWayland::Client::PlasmaWindowManagement::windowCreated, this, [this](KWayland::Client::PlasmaWindow *w) {
                             m_widToUuid.insert(w->internalId(), w->uuid());
                         });

                     });

    m_registry->setup();
    m_connection->roundtrip();
}

QString WaylandUtils::uuidFromWindowId(const QString &wid)
{
    QByteArray uuid = m_widToUuid.value(wid.toUInt());
    if (!uuid.isEmpty()) {
        return {uuid};
    } else {
        qWarning() << "Can't get window uuid from winId" << wid;
        return {};
    }
}
