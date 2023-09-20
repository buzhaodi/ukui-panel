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

#ifndef UKUI_PANEL_WIDGETINTERFACE_H
#define UKUI_PANEL_WIDGETINTERFACE_H
#define WidgetInterface_iid "org,ukui.panel.widget.interface"
#define WIDGET_INTERFACE_VERSION "1.0.0"
#include <QQmlContext>
#include "widget.h"
namespace UkuiPanel
{

class WidgetInterface
{
public:
    WidgetInterface(Widget *widget, QQmlContext *context){
        Q_UNUSED(widget)
        Q_UNUSED(context)
    };
};
}
Q_DECLARE_INTERFACE(UkuiPanel::WidgetInterface, WidgetInterface_iid)

#endif //UKUI_PANEL_WIDGETINTERFACE_H
