/*
 * Copyright (C) 2024, KylinSoft Co., Ltd.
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

import QtQuick 2.15
import QtQuick.Layouts 1.15

import org.ukui.quick.widgets 1.0
import org.ukui.quick.container 1.0
import org.ukui.quick.items 1.0
import org.ukui.quick.platform 1.0

WidgetContainerItem {
    id: containerItem
    property int orientation: WidgetContainer.orientation
    property bool isHorizontal: orientation === Types.Horizontal

    LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
    LayoutMirroring.childrenInherit: true
    onParentChanged: {
        anchors.fill = parent
    }
    Repeater {
        id: widgetRepeater
        model: containerItem.widgetItemModel
        delegate:widgetItemComponent
    }
    Component {
        id: widgetItemComponent
        Item {
            id: widgetParent
            property Item widgetItem: model.widgetItem
            z: widgetItem.z
            anchors.fill: containerItem
            onWidgetItemChanged: {
                if (widgetItem) {
                    widgetItem.parent = widgetParent
                    widgetItem.anchors.fill = Qt.binding(function () {
                        return widgetParent
                    })
                    widgetItem.z = widgetItem.Widget.id === desktop.wallpaper ? -1 : 1;
                }
            }
        }
    }
}
