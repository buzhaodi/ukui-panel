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
 * Authors: qiqi49 <qiqi@kylinos.cn>
 *          hxf <hewenfei@kylinos.cn>
 *
 */

import QtQuick 2.12
import QtQuick.Layouts 1.12
import org.ukui.quick.widgets 1.0
import org.ukui.quick.items 1.0
import org.ukui.quick.platform 1.0
import org.ukui.panel.taskManager 1.0 as UkuiTaskManager

WidgetItem {
    Layout.objectName: "layout"

    property bool isHorizontal: Widget.orientation === Types.Horizontal
    property int maxLength: {
        if (isHorizontal) {
            return parent.Layout.maximumWidth ? parent.Layout.maximumWidth : parent.width;
        } else {
            return parent.Layout.maximumHeight ? parent.Layout.maximumHeight : parent.height;
        }
    }
    property bool isIntervactive: {
        if (isHorizontal) {
            return taskManagerView.view.contentWidth > taskManagerView.view.width
        } else {
            return taskManagerView.view.contentHeight > taskManagerView.view.height
        }
    }
    Layout.fillWidth: !isHorizontal
    Layout.fillHeight: isHorizontal
    Layout.preferredWidth: isHorizontal ? childrenRect.width : width
    Layout.preferredHeight: isHorizontal ? height : childrenRect.height

    onWidgetWindowChanged: {
        if (widgetWindow) {
            widgetWindow.onVisibleChanged.connect(updateWindowVisible);
        }
    }

    function updateWindowVisible() {
        taskManagerView.view.windowVisible = widgetWindow.visible;
    }

    GridLayout {
        id: gridLayout
        width: isHorizontal ? (isIntervactive ? maxLength : taskManagerView.width) : parent.width
        height: isHorizontal ? parent.height : (isIntervactive ? maxLength : taskManagerView.height)
        columnSpacing: 5
        rowSpacing: 5
        columns: taskManagerView.view.isHorizontal ? 2 : 1
        rows: taskManagerView.view.isHorizontal ? 1 : 2

        // taskManager
        MouseArea {
            id: wheelArea
            Layout.preferredWidth: isHorizontal ? taskManagerView.width : parent.width
            Layout.preferredHeight: isHorizontal ? parent.height : taskManagerView.height

            enabled: isIntervactive
            onWheel: (wheel) => {
                if (taskManagerView.view.isHorizontal) {
                    taskManagerView.view.flick(wheel.angleDelta.y * 5, 0)
                } else {
                    taskManagerView.view.flick(0, wheel.angleDelta.y * 5)
                }
            }

            UkuiTaskManager.TaskManagerView {
                id: taskManagerView
                width: isHorizontal ? childrenRect.width : parent.width
                height: isHorizontal ? parent.height : childrenRect.height
                view.width: maxLength < view.contentItem.childrenRect.width ? (maxLength - buttonBase.width - gridLayout.columnSpacing)
                                                                            : view.contentItem.childrenRect.width
                view.height: maxLength < view.contentItem.childrenRect.height ? (maxLength - buttonBase.height - gridLayout.rowSpacing)
                                                                            : view.contentItem.childrenRect.height
            }
        }

        // 超长滚动按钮
        StyleBackground {
            id: buttonBase
            Layout.preferredHeight: taskManagerView.view.isHorizontal ? 40 : 80
            Layout.preferredWidth: taskManagerView.view.isHorizontal ? 80 : 40 // TODO
            Layout.alignment: taskManagerView.view.isHorizontal ? Qt.AlignVCenter : Qt.AlignHCenter
            Layout.margins: 2
            visible: isIntervactive

            paletteRole: Theme.Text
            useStyleTransparency: false
            alpha: 0.1
            radius: 12

            RowLayout {
                spacing: 0
                width: 80
                height: 40
                rotation: taskManagerView.view.isHorizontal ? 0 : 90
                anchors.centerIn: parent

                // 上一页
                MouseArea {
                    Layout.fillHeight: true
                    Layout.fillWidth: true
                    onClicked: {
                        taskManagerView.view.positionViewAtBeginning();
                    }
                    Icon {
                        width: 16; height: width
                        anchors.centerIn: parent
                        mode: Icon.AutoHighlight
                        source: {
                            if (taskManagerView.view.isHorizontal) {
                                return (taskManagerView.view.atXBeginning) ? "://org.ukui.panel.taskManager/qml/icon/ukui-start-symbolic-disable.svg" : "://org.ukui.panel.taskManager/qml/icon/ukui-start-symbolic.svg"
                            } else {
                                return (taskManagerView.view.atYBeginning) ? "://org.ukui.panel.taskManager/qml/icon/ukui-start-symbolic-disable.svg" : "://org.ukui.panel.taskManager/qml/icon/ukui-start-symbolic.svg"
                            }
                        }
                    }
                }

                StyleBackground {
                    Layout.fillHeight: true
                    Layout.preferredWidth: 1
                    paletteRole: Theme.Text
                    useStyleTransparency: false
                    alpha: 0.15
                }

                // 下一页
                MouseArea {
                    Layout.fillHeight: true
                    Layout.fillWidth: true
                    onClicked: {
                        // taskManagerView.view.positionViewAtEnd()存在显示不全的问题
                        taskManagerView.view.positionViewAtIndex(taskManagerView.view.count - 1, ListView.End);
                    }
                    Icon {
                        width: 16; height: width
                        anchors.centerIn: parent
                        mode: Icon.AutoHighlight
                        source: {
                            if (taskManagerView.view.isHorizontal) {
                                return (taskManagerView.view.atXEnd) ? "://org.ukui.panel.taskManager/qml/icon/ukui-end-symbolic-disable.svg" : "://org.ukui.panel.taskManager/qml/icon/ukui-end-symbolic.svg"
                            } else {
                                return (taskManagerView.view.atYEnd) ? "://org.ukui.panel.taskManager/qml/icon/ukui-end-symbolic-disable.svg" : "://org.ukui.panel.taskManager/qml/icon/ukui-end-symbolic.svg"
                            }
                        }
                    }
                }
            }
        }
    }
}
