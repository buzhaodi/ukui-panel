/*
* Copyright (C) 2025, KylinSoft Co., Ltd.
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
 * Authors: iaom <zhangpengfei@kylinos.cn>
 *
 */

#ifndef UKUI_PANEL_START_MENU_BUTTON_H
#define UKUI_PANEL_START_MENU_BUTTON_H

#include <QObject>
class QGSettings;
class QScreen;
class UkuiWallpaper : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString wallpaperFile READ wallpaperFile NOTIFY wallpaperFileChanged)
    Q_PROPERTY(QString wallpaperColor READ wallpaperColor NOTIFY wallpaperColorChanged)
    Q_PROPERTY(QString wallpaperOption READ wallpaperOption NOTIFY wallpaperOptionChanged)
    Q_PROPERTY(QScreen *screen READ screen WRITE setScreen NOTIFY screenChanged REQUIRED)
public:
    explicit UkuiWallpaper(QObject *parent=nullptr);

    QString wallpaperFile() const;
    QString wallpaperColor() const;
    QString wallpaperOption() const;
    QScreen* screen() const;
    void setScreen(QScreen *screen);

Q_SIGNALS:
    void wallpaperFileChanged();
    void wallpaperColorChanged();
    void wallpaperOptionChanged();
    void screenChanged();

private:
    QString m_wallpaperFile;
    QString m_wallpaperColor;
    QString m_wallpaperOption;
    QGSettings *m_gSettings;
    QScreen *m_screen;
};

#endif //UKUI_PANEL_START_MENU_BUTTON_H
