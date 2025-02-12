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

#include "ukui-wallpaper.h"
#include <QGSettings>
#include <QVariant>
#define BACKGROUND_MATE_SETTINGS "org.mate.background"
static const QString PICTURE_FILENAME = QStringLiteral("pictureFilename");
static const QString PICTURE_OPTIONS= QStringLiteral("pictureOptions");
static const QString PRIMARY_COLOR= QStringLiteral("primaryColor");

UkuiWallpaper::UkuiWallpaper(QObject* parent)
{
    if (QGSettings::isSchemaInstalled(BACKGROUND_MATE_SETTINGS)) {
        m_gSettings = new QGSettings(BACKGROUND_MATE_SETTINGS, QByteArray(), this);
        if (m_gSettings->keys().contains(PICTURE_FILENAME)) {
            m_wallpaperFile = m_gSettings->get(PICTURE_FILENAME).toString();
        }
        if (m_gSettings->keys().contains(PICTURE_OPTIONS)) {
            m_wallpaperOption = m_gSettings->get(PICTURE_OPTIONS).toString();
        }
        if (m_gSettings->keys().contains(PRIMARY_COLOR)) {
            m_wallpaperColor = m_gSettings->get(PRIMARY_COLOR).toString();
        }
        connect(m_gSettings, &QGSettings::changed, this, [&](const QString &key) {
            if (key == PICTURE_FILENAME) {
                m_wallpaperFile = m_gSettings->get(PICTURE_FILENAME).toString();
                Q_EMIT wallpaperFileChanged();
            } else if (key == PICTURE_OPTIONS) {
                m_wallpaperOption = m_gSettings->get(PICTURE_OPTIONS).toString();
                Q_EMIT wallpaperOptionChanged();
            } else if(key == PRIMARY_COLOR) {
                m_wallpaperColor = m_gSettings->get(PRIMARY_COLOR).toString();
                Q_EMIT wallpaperColorChanged();
            }
        });
    }
}

QString UkuiWallpaper::wallpaperFile() const
{
    return m_wallpaperFile;
}

QString UkuiWallpaper::wallpaperColor() const
{
    return m_wallpaperColor;
}

QString UkuiWallpaper::wallpaperOption() const
{
    return m_wallpaperOption;
}

QScreen* UkuiWallpaper::screen() const
{
    return m_screen;
}

void UkuiWallpaper::setScreen(QScreen* screen)
{
    if (m_screen != screen) {
        m_screen = screen;
        Q_EMIT screenChanged();
    }
}
