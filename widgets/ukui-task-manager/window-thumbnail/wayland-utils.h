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
#ifndef UKUI_PANEL_WAYLAND_UTILS_H
#define UKUI_PANEL_WAYLAND_UTILS_H

#include <QString>
#include <QObject>
#include <QMap>
#include <KWayland/Client/plasmawindowmanagement.h>
#include <KWayland/Client/registry.h>
#include <KWayland/Client/connection_thread.h>

class WaylandUtils : public QObject
{
    Q_OBJECT
public:
    explicit WaylandUtils(QObject *parent = nullptr);
    Q_INVOKABLE QString uuidFromWindowId(const QString& wid);
private:
    KWayland::Client::Registry *m_registry = nullptr;
    KWayland::Client::PlasmaWindowManagement *m_windowManagement = nullptr;
    KWayland::Client::ConnectionThread *m_connection = nullptr;

    QMap<uint, QByteArray> m_widToUuid;
};


#endif //UKUI_PANEL_WAYLAND_UTILS_H
