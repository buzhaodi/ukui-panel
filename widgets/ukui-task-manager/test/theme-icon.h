/*
 * Copyright (C) 2023, KylinSoft Co., Ltd.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 *
 * Authors: hxf <hewenfei@kylinos.cn>
 *
 */

#ifndef UKUI_MENU_THEME_ICON_H
#define UKUI_MENU_THEME_ICON_H

#include <QQuickPaintedItem>
#include <QIcon>

namespace TaskManager {

class ThemeIcon : public QQuickPaintedItem
{
    Q_OBJECT
    Q_PROPERTY(bool disable READ disable WRITE setDisable)
    Q_PROPERTY(int  radius READ radius WRITE setRadius)
    Q_PROPERTY(QIcon icon READ getIcon WRITE setIcon)
public:
    explicit ThemeIcon(QQuickItem *parent = nullptr);

    void paint(QPainter *painter) override;

    bool disable() const;
    void setDisable(bool disable);

    int radius();
    void setRadius(int radius);

    QIcon getIcon();
    void setIcon(const QIcon &icon);

private:
    bool m_disabled = false;
    int  m_radius = 0;
    QIcon m_icon;

    static QColor symbolicColor;

};

}

#endif // UKUI_MENU_THEME_ICON_H
