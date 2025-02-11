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
 */

#ifndef DESKTOP_H
#define DESKTOP_H

#include <island-view.h>
#include <QLoggingCategory>
#include "screens-manager.h"

namespace UkuiQuick {
class WindowProxy;
}

Q_DECLARE_LOGGING_CATEGORY(PANEL_DESKTOP)

namespace UkuiPanel {
/**
 * 桌面UI层级：
 * 图标布局插件(container)
 * --------
 * 壁纸水印(widget)
 * ----------
 * 壁纸插件(widget)
 * -------
 * mainView(container)
 * -------
 * 桌面窗口
 */
class Desktop : public UkuiQuick::IslandView
{
    Q_OBJECT
    Q_PROPERTY(QString wallpaper READ wallpaper NOTIFY wallpaperChanged)
    Q_PROPERTY(QString desktopView READ desktopView NOTIFY desktopViewChanged)
public:
    Desktop(Screen* screen, int id, QWindow* parent = nullptr);
    void setDesktopScreen(Screen* screen);
    QString wallpaper() const;
    QString desktopView() const;
    void setWallpaperWidget(const QString &id);
    void setDesktopViewWidget(const QString &id);

public Q_SLOTS:
    void primaryScreenChanged(Screen *screen);

Q_SIGNALS:
    void wallpaperChanged();
    void desktopViewChanged();

private:
    void initMainContainer();
    void updateGeometry();
    void initConfig();
    void loadWidgets();

    int m_id;
    Screen* m_screen{nullptr};
    QString m_wallpaperWidget;
    QString m_desktopViewWidget;
    UkuiQuick::WindowProxy* m_windowProxy = nullptr;
};
}

#endif //DESKTOP_H
