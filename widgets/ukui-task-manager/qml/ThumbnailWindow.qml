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
import QtQuick.Window 2.15

import org.ukui.quick.items 1.0
import org.ukui.windowThumbnail 1.0
import org.ukui.quick.platform 1.0 as Platform
import org.ukui.panel.taskManager 1.0 as UkuiTaskManager

MouseArea {
    id: baseMouseArea

    property alias thumbnailLayout: listView
    hoverEnabled: true

    property bool menuVisible: false
    property int layoutSpacing: 8
    property int thumbnailImplicitHeight: 192

    function menuAboutToHide() {
        baseMouseArea.menuVisible = false;
    }

    Component.onCompleted: {
        taskManager.viewModel.menuAboutToHide.connect(menuAboutToHide)
    }
    Component.onDestruction: {
        taskManager.viewModel.menuAboutToHide.disconnect(menuAboutToHide)
    }

    function determineListViewSize() {
        if (isHorizontal) {
            listViewBase.determineHeight();
        } else {
            listViewBase.determineWidth();
        }
    }

    StyleBackground {
        id: listViewBase
        paletteRole: Platform.Theme.Base
        useStyleTransparency: false

        // 窗口尺寸不能为0
        onWidthChanged: {
            baseMouseArea.width = Math.max(listViewBase.width, 1);
            baseMouseArea.height = Math.max(listViewBase.height, 1);
        }
        onHeightChanged: {
            baseMouseArea.width = Math.max(listViewBase.width, 1);
            baseMouseArea.height = Math.max(listViewBase.height, 1);
        }
        function determineHeight() {
            var totalWidth = 0;
            var thumbnailHeight = 144;
            if (!currentWinIdList) {
                return;
            }

            for (var i = 0; i < currentWinIdList.length; i++) {
                var itemGeometry = UkuiTaskManager.WindowManager.geometry(currentWinIdList[i]);
                totalWidth = totalWidth + (itemGeometry.width * (thumbnailHeight / itemGeometry.height));
            }

            var otherAreaSize;
            // 其余区域的大小，包括间距和预览图的margin
            otherAreaSize = layoutSpacing * 2 * listView.count + 6 * (listView.count - 1);
            if ((Screen.width - 16 - otherAreaSize) < totalWidth) {
                thumbnailHeight = thumbnailHeight * (Screen.width - 16 - otherAreaSize) / totalWidth;
            }

            var listPreHeight = thumbnailHeight + 48;
            if (listPreHeight < 124) {
                listView.state = "list";
                listView.isList = true;
                return;
            } else {
                listView.preChildrenSize = listPreHeight;
                listView.state = "thumbnail";
                listView.isList = false;
            }
        }

        function determineWidth() {
            var totalHeight = 0;
            var thumbnailWidth = 176;
            if (!currentWinIdList) {
                return;
            }

            for (var i = 0; i < currentWinIdList.length; i++) {
                var itemGeometry = UkuiTaskManager.WindowManager.geometry(currentWinIdList[i]);
                totalHeight = totalHeight + (itemGeometry.height * (thumbnailWidth / itemGeometry.width));
            }

            var otherAreaSize;
            // 其余区域的大小，包括间距和预览图的margin,以及纵向布局时的title高度（24）
            otherAreaSize = (layoutSpacing * 3 + 24) * listView.count + 6 * (listView.count - 1);

            if ((Screen.height - 16 - otherAreaSize) < totalHeight) {
                thumbnailWidth = thumbnailWidth * (Screen.height - 16 - otherAreaSize) / totalHeight;
            }

            var listPreWidth = thumbnailWidth + 16;
            if (listPreWidth < 124) {
                listView.state = "list";
                listView.isList = true;
                return;
            } else {
                listView.preChildrenSize = listPreWidth;
                listView.state = "thumbnail";
                listView.isList = false;
            }
        }

        ListView {
            id: listView
            property bool isList
            property int preChildrenSize
            state: ""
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
                        width: contentItem.childrenRect.width
                        height: contentItem.childrenRect.height
                        interactive: false
                        orientation: isHorizontal ? ListView.Horizontal : ListView.Vertical
                        spacing: 6
                        anchors.margins: 0
                    }
                    PropertyChanges {
                        target: listViewBase
                        width: listView.width
                        height: listView.height
                        alpha: 0
                    }
                }
            ]
            onCountChanged: {
                baseMouseArea.determineListViewSize()
            }

            model: thumbnailModel
            delegate: MouseArea {
                id: itemMouseArea
                width: childrenRect.width
                height: childrenRect.height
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
                    var winIds = [model.winId];
                    if (baseMouseArea.menuVisible || containsMouse) {
                        activeTimer.interval = 500;
                        activeTimer.activeWinIds = winIds;
                        activeTimer.start();
                    } else {
                        activeTimer.stop();
                        UkuiTaskManager.TaskManager.activateWindowView("");
                    }
                }

               onContainsMouseChanged: activateWindowView()

                onClicked: {
                    if (mouse.button === Qt.RightButton) {
                        var actions = UkuiTaskManager.TaskManager.windowActions(model.winId);
                        baseMouseArea.menuVisible = taskManager.viewModel.openMenu(true, actions, listView);
                    } else {
                        UkuiTaskManager.TaskManager.activateWindow(model.winId);
                    }
                }
                Loader {
                    WindowThumbnailMprisModel {
                        id: mprisModel
                        winID: model.winId
                    }
                    property string modelData: model.winId
                    property var title: windowTitles ? windowTitles[model.winId] : ""
                    property var icon: windowIcons ? windowIcons[model.winId] : ""
                    property var windowThumbnailMprisModel: mprisModel
                    property bool mouseAreaContainsMouse: itemMouseArea.containsMouse
                    property bool mouseAreaContainsPress: itemMouseArea.containsPress
                    property bool isThumbnailWidthBased: !isHorizontal

                    // mprisModel.count > 0为mpris音视频预览图
                    sourceComponent: (mprisModel.count > 0) ? mprisPlayerComponent : thumbnailComponent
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
            visible: listView.state === "list"
            contentItem: StyleBackground {
                radius: width / 2
                useStyleTransparency: false
                paletteRole: Platform.Theme.Text
                alpha: 0.3
            }
        }
    }

    Component {
        id: thumbnailComponent
        WindowThumbnailContainer {
            width: listView.isList ? 220 : (isThumbnailWidthBased ? listView.preChildrenSize : contentWidth)
            height: listView.isList ? 36 : (isThumbnailWidthBased ? contentHeight : listView.preChildrenSize)

            property real contentHeight: childrenRect.height
            property real contentWidth: childrenRect.width

            isList: listView.isList
            spacing: layoutSpacing
            containerIcon: icon
            containerTitle: title === undefined ? "" : title
            containsMouse: mouseAreaContainsMouse
            containsPress: mouseAreaContainsPress
            isWidthBased: isThumbnailWidthBased

            onCloseButtonClicked: {
                UkuiTaskManager.TaskManager.activateWindowView("");
                UkuiTaskManager.TaskManager.execSpecifiedAction(UkuiTaskManager.Action.Close, modelData);
            }
        }
    }

    Component {
        id: mprisPlayerComponent

        StyleBackground {
            paletteRole: Platform.Theme.Base
            useStyleTransparency: false
            alpha: 0.75
            width: childrenRect.width
            height: childrenRect.height

            MprisPlayerThumbnail {
                width: childrenRect.width
                height: childrenRect.height

                mprisModel: windowThumbnailMprisModel
                containerIcon: icon
                containerTitle: title === undefined ? "" : title
                containsMouse: mouseAreaContainsMouse
                onCloseButtonClicked: {
                    UkuiTaskManager.TaskManager.activateWindowView("");
                    UkuiTaskManager.TaskManager.execSpecifiedAction(UkuiTaskManager.Action.Close, modelData);
                }
            }
        }
    }
}
