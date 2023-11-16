/*
 *
 *  Copyright (C) 2023, KylinSoft Co., Ltd.
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <https://www.gnu.org/licenses/>.
 *
 *  Authors: qiqi49 <qiqi@kylinos.cn>
 *
 */

import QtQuick 2.15
import QtQuick.Layouts 1.15
import QtQuick.Controls 2.15

import org.ukui.quick.views 1.0
import org.ukui.quick.types 1.0
import org.ukui.quick.items 1.0
import org.ukui.windowThumbnail 1.0
import org.ukui.panel.taskManager 1.0 as UkuiTaskManager

ContentWindow {
    id: thumbnailView
    margin.bottom: 8
    position: Position.BottomLeft

    property bool viewPrepared: thumbnailPrepared || baseMouseArea.containsMouse
    property int layoutSpacing: 8
    property int thumbnailImplicitHeight: 192

    MouseArea {
        id: baseMouseArea
        width: childrenRect.width
        height: childrenRect.height
        hoverEnabled: true

        Timer {
            interval: 500
            running: thumbnailView.viewPrepared
            onTriggered: {
                itemVisible = true;
                thumbnailView.show()
                baseMouseArea.determineHeight();
            }
        }
        Timer {
            interval: 300
            running: !thumbnailView.viewPrepared
            onTriggered: {
                UkuiTaskManager.TaskManager.activateWindowView("");
                thumbnailView.hide();
                itemVisible = false;
            }
        }


        function determineHeight() {
            var totalWidth = 0;
            var thumbnailHeight = 144;
            for (var i = 0; i < currentWinIdList.length; i ++) {
                var itemGeometry = UkuiTaskManager.WindowManager.geometry(currentWinIdList[i]);
                totalWidth = totalWidth + (itemGeometry.width * (thumbnailHeight / itemGeometry.height));
            }

            if ((thumbnailView.screen.geometry.width - 16 - layoutSpacing*2*listView.count - 6*(listView.count-1)) < totalWidth) {
                thumbnailHeight = thumbnailHeight * (thumbnailView.screen.geometry.width - 16 - layoutSpacing*2*listView.count - 6*(listView.count-1)) / totalWidth;
            }

            var listPreHeight = thumbnailHeight + 48;
            if (listPreHeight < 124) {
                listView.state = "list";
                listView.isList = true;
                return;
            } else {
                listView.preChildrenHeight = listPreHeight;
                listView.state = "thumbnail";
                listView.isList = false;
            }
        }

        StyleBackground {
            id: listViewBase
            paletteRole: Theme.Base
            useStyleTransparency: false

            ListView {
                id: listView
                property bool isList
                property int preChildrenHeight
                state: ""
                onCountChanged:  baseMouseArea.determineHeight()
                ScrollBar.vertical: scrollBarControl
                boundsBehavior: Flickable.StopAtBounds
                anchors.left: parent.left
                anchors.verticalCenter: parent.verticalCenter

                states: [
                    State {
                        name: "list"
                        PropertyChanges {
                            target: listView
                            width: 220
                            height: 360
                            interactive: true
                            orientation: ListView.Vertical
                            spacing: 0
                            anchors.margins: 4
                        }
                        PropertyChanges {
                            target: listViewBase
                            //列表模式下，有4margins的间距
                            width: childrenRect.width + 4
                            height: listView.height + 8
                            alpha: 0.75
                        }
                    },
                    State {
                        name: "thumbnail"
                        PropertyChanges {
                            target: listView
                            width: contentWidth
                            height: preChildrenHeight
                            interactive: false
                            orientation: ListView.Horizontal
                            spacing: 6
                            anchors.margins: 0
                        }
                        PropertyChanges {
                            target: listViewBase
                            width: childrenRect.width
                            height: listView.height
                            alpha: 0
                        }
                    }
                ]
                model: currentWinIdList
                delegate: StyleBackground {
                    // height跟随外部listView, width跟随内部thumbnail
                    width: layoutLoader.width
                    height: listView.isList ? 36 : listView.height
                    paletteRole: (listView.isList && itemMouseArea.containsMouse) ? Theme.BrightText : Theme.Base
                    useStyleTransparency: false
                    // 列表视图下，listview底部有一个铺满窗口的0.75 Base
                    alpha: !listView.isList ? 0.75 : itemMouseArea.containsPress ? 0.10 : itemMouseArea.containsMouse ? 0.05 : 0
                    radius: listView.isList ? 4 : 12

                    MouseArea {
                        id: itemMouseArea
                        anchors.fill: parent
                        hoverEnabled: true
                        acceptedButtons: Qt.LeftButton | Qt.RightButton

                        Timer {
                            id: activeTimer
                            property var activeWinIds: []
                            onTriggered: {
                                UkuiTaskManager.TaskManager.activateWindowView(activeTimer.activeWinIds)
                            }
                        }

                        function activateWindowView() {
                            var winIds = [modelData, String(thumbnailView.getWinId())];
                            if (thumbnailView.menuVisible || containsMouse) {
                                activeTimer.interval = 500;
                                activeTimer.activeWinIds = winIds;
                                activeTimer.start();
                            } else {
                                activeTimer.interval = 0;
                                activeTimer.activeWinIds = "";
                                activeTimer.start();
                            }
                        }
                        onContainsMouseChanged: activateWindowView()

                        onClicked: {
                            if (mouse.button === Qt.RightButton) {
                                // thumbnailView.openMenu(modelData);
                            } else {
                                UkuiTaskManager.TaskManager.activateWindow(modelData);
                            }
                        }

                        Loader {
                            id: layoutLoader
                            height: parent.height
                            width: item.width
                            sourceComponent: listView.isList ? listLayout : thumbnailLayout
                        }

                        Component {
                            id: thumbnailLayout
                            ColumnLayout {
                                id: baseLayout
                                width: windowThumbnail.width + layoutSpacing*2
                                spacing: 0

                                RowLayout {
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 24
                                    Layout.maximumHeight: 24
                                    Layout.margins: layoutSpacing
                                    Layout.bottomMargin: 0
                                    visible: windowThumbnail.thumbnailMprisModel.count <= 0

                                    ThemeIcon {
                                        Layout.preferredHeight: 24
                                        Layout.preferredWidth: 24
                                        Layout.rightMargin: layoutSpacing
                                        source: UkuiTaskManager.TaskManager.windowIcon(modelData)
                                    }
                                    StyleText {
                                        Layout.fillHeight: true
                                        Layout.fillWidth: true
                                        text: UkuiTaskManager.TaskManager.windowTitle(modelData)
                                        elide: Text.ElideRight
                                        verticalAlignment: Text.AlignVCenter
                                    }
                                    MouseArea {
                                        Layout.preferredHeight: 16
                                        Layout.preferredWidth: 16
                                        Layout.alignment: Qt.AlignVCenter | Qt.AlignRight
                                        hoverEnabled: true
                                        visible: itemMouseArea.containsMouse

                                        Rectangle {
                                            color: "red"
                                            radius: 4
                                            anchors.fill: parent
                                            visible: parent.containsMouse
                                        }
                                        ThemeIcon {
                                            anchors.fill: parent
                                            source: "file:///usr/share/icons/ukui-icon-theme-fashion/scalable/actions/window-close-symbolic.svg"
                                        }
                                        onClicked: {
                                            UkuiTaskManager.TaskManager.activateWindowView("");
                                            UkuiTaskManager.TaskManager.execSpecifiedAction(UkuiTaskManager.Action.Close, modelData);
                                        }
                                    }
                                }

                                WindowThumbnail {
                                    id: windowThumbnail
                                    Layout.fillHeight: true
                                    Layout.preferredWidth: childrenRect.width
                                    Layout.alignment: Qt.AlignHCenter
                                    Layout.margins: layoutSpacing

                                    fixHeight: true
                                    winId: thumbnailView.visible ? modelData : ""
                                }
                            }
                        }
                        Component {
                            id: listLayout
                            Item {
                                width: 220
                                RowLayout {
                                    anchors.fill: parent
                                    anchors.margins: 8

                                    ThemeIcon {
                                        Layout.preferredHeight: 16
                                        Layout.preferredWidth: 16
                                        source: UkuiTaskManager.TaskManager.windowIcon(modelData)
                                    }
                                    StyleText {
                                        Layout.fillHeight: true
                                        Layout.fillWidth: true
                                        text: UkuiTaskManager.TaskManager.windowTitle(modelData)
                                        elide: Text.ElideRight
                                        verticalAlignment: Text.AlignVCenter
                                    }
                                    MouseArea {
                                        Layout.preferredHeight: 16
                                        Layout.preferredWidth: 16
                                        Layout.alignment: Qt.AlignVCenter | Qt.AlignRight
                                        hoverEnabled: true
                                        visible: itemMouseArea.containsMouse

                                        Rectangle {
                                            color: "red"
                                            radius: 4
                                            anchors.fill: parent
                                            visible: parent.containsMouse
                                        }
                                        ThemeIcon {
                                            anchors.fill: parent
                                            source: "file:///usr/share/icons/ukui-icon-theme-fashion/scalable/actions/window-close-symbolic.svg"
                                        }
                                        onClicked: {
                                            UkuiTaskManager.TaskManager.activateWindowView("");
                                            UkuiTaskManager.TaskManager.execSpecifiedAction(UkuiTaskManager.Action.Close, modelData);
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
            ScrollBar {
                id: scrollBarControl
                height: parent.height
                width: (size < 1 && size > 0) ? 16 : 0
                padding: 5
                anchors.left: listView.right
                anchors.top: parent.top
                contentItem: StyleBackground {
                    radius: width / 2
                    useStyleTransparency: false
                    paletteRole: Theme.Text
                    alpha: 0.3
                }
            }
        }
    }
}
