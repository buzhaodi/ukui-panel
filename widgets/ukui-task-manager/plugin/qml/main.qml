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
 *  * Authors: qiqi49 <qiqi@kylinos.cn>
 *
 */

import QtQuick 2.12
import QtQuick.Layouts 1.12
import org.ukui.panel.widgets 1.0

WidgetItem {
    width: childrenRect.width
    height: childrenRect.height

    Layout.objectName: "layout"
    Layout.fillHeight: true
    Layout.fillWidth: true

    TaskManagerView {
        id: taskManagerView
        orientation: (Widget.orientation == ContainerProperty.Horizontal) ? ListView.Horizontal : ListView.Vertical
        height: (Widget.orientation == ContainerProperty.Horizontal) ? parent.height : childrenRect.height
        width: (Widget.orientation == ContainerProperty.Horizontal) ? childrenRect.width : parent.width
        screen: Widget.container.screen
    }

    function dataChangedMonitor(key) {
        if (key === "mergeIcons") {
            // mergeIcons value: 1(no merge)
            if (parseInt(Widget.globalConfig.getValue("mergeIcons"))=== 0) {
                taskManagerView.isMergeApp = true;
            } else {
                taskManagerView.isMergeApp = false;
            }
        }
    }

    //~/.config/org.ukui/widget-config-global/org.ukui.panel.taskManager.conf
    // Widget.globalConfig.getValue("mergeIcons")
    // Widget.globalConfig.getValue("quickLauncher/0")
    Component.onCompleted: {
        Widget.globalConfig.configChanged.connect(dataChangedMonitor);
        if (parseInt(Widget.globalConfig.getValue("mergeIcons"))=== 0) {
            taskManagerView.isMergeApp = true;
        } else {
            taskManagerView.isMergeApp = false;
        }
    }
}
