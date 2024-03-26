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
import QtQml.Models 2.12
import QtQuick.Layouts 1.12

import org.ukui.quick.widgets 1.0
import org.ukui.panel.taskManager 1.0 as UkuiTaskManager
import org.ukui.quick.items 1.0 as Items
import org.ukui.quick.platform 1.0 as Platform

ListView {
    id: baseView
    property bool isMergeApp: false
    property int dragStartIndex: 0
    property bool isBusy: false
    property int itemSize: (orientation == ListView.Horizontal) ? height : width
    property var screen
    property int panelPosition: Widget.container.position
    spacing: 4

    interactive: false

    UkuiTaskManager.TaskManagerFilterModel {
        id: proxyModel
        sourceModel: UkuiTaskManager.TaskManager
        screen: baseView.screen
    }
    model: DelegateModel {
        id: visualModel
        model: proxyModel
        delegate: DropArea {
            id: dropArea
            property int order: DelegateModel.itemsIndex

            width: orientation == ListView.Horizontal ? content.width : baseView.itemSize
            height: orientation == ListView.Horizontal ? baseView.itemSize : content.height

            onWidthChanged: {
                if(baseView.isBusy) {
                    baseView.forceLayout();
                }
            }

            onEntered: {
                if (drag.y >= baseView.itemSize || drag.y <= 0) {
                    visualModel.items.move(baseView.count - 1, dropArea.order);
                } else {
                    visualModel.items.move(drag.source.draggableOrder, dropArea.order);
                }
            }
            onExited: {
                if (drag.y >= baseView.itemSize || drag.y <= 0) {
                    visualModel.items.move(drag.source.draggableOrder, baseView.count - 1);
                }
            }

            Item {
                id: draggableItem
                property int draggableOrder: dropArea.order
                anchors.fill: parent

                Drag.supportedActions: Qt.CopyAction
                Drag.dragType: Drag.Automatic
                Drag.active: mouseArea.drag.active

                function grabImage() {
                    var icon = mouseGrabImage.createObject(draggableItem, { width: baseView.itemSize, height: baseView.itemSize, source: model.Icon})
                    icon.grabToImage(function(result) {
                        draggableItem.Drag.imageSource = result.url
                        return result;
                    });
                    icon.opacity = 0;
                }
            }
            MouseArea {
                id: mouseArea
                width: orientation == ListView.Horizontal ? content.width : baseView.itemSize
                height: orientation == ListView.Horizontal ? baseView.itemSize : content.height

                hoverEnabled: true
                acceptedButtons: Qt.LeftButton | Qt.RightButton

                // *********drag*********
                drag.target: draggableItem
                drag.onActiveChanged: {
                    if (drag.active) {
                        baseView.isBusy = true;
                        if (baseView.isMergeApp) {
                            contentHide();
                        } else {
                            content.item.toDraggingFinished.connect(contentHide);
                        }

                    } else {
                        baseView.isBusy = false;
                        content.opacity = 1;
                        if (baseView.isMergeApp) {
                            dragFinished();
                        } else {
                            content.item.toNormalFinished.connect(dragFinished);
                        }
                    }
                }

                function contentHide() {
                    content.opacity = 0;
                }

                function dragFinished() {
                    proxyModel.setOrder(visualModel.model.index(baseView.dragStartIndex, 0), dropArea.order);
                }

                // *********mouseEvent*********
                onPressed: {
                    draggableItem.grabImage();
                    baseView.dragStartIndex = draggableItem.draggableOrder;
                }

                onClicked: {
                    if (mouse.button === Qt.RightButton) {
                        proxyModel.openMenu(false, model.Actions, baseView);
                    } else {
                        if (CurrentWinIdList.length === 0) {
                            visualModel.model.launch(visualModel.model.index(model.index, 0));
                            return;
                        }
                        var index = -1;
                        if (CurrentWinIdList.length === 1) {
                            index = 0;
                        } else if (!isMergeApp) {
                            index = content.item.indexAt(mouseX, mouseY);
                        }

                        if (index === -1) {
                            return;
                        }

                        var currentWinId = CurrentWinIdList[index];
                        if (UkuiTaskManager.TaskManager.windowIsActivated(currentWinId)) {
                            UkuiTaskManager.TaskManager.execSpecifiedAction(UkuiTaskManager.Action.Minimize, currentWinId);
                        } else {
                            UkuiTaskManager.TaskManager.activateWindow(currentWinId);
                        }
                    }
                }

                Loader {
                    id: content
                    property var currentWinIdList: model.CurrentWinIdList
                    property var modelIcon: model.Icon
                    property var demandsAttentionWinIdList: model.DemandsAttentionWinIdList
                    property var hasActiveWindow: model.HasActiveWindow
                    property var index: model.index
                    property var windowTitles: model.WindowTitles
                    property var windowIcons: model.WindowIcons

                    sourceComponent: (isMergeApp || (currentWinIdList.length === 0)) ? appIconComponent : applistComponent
                    onCurrentWinIdListChanged: {
                        if (!currentWinIdList) {
                            currentWinIdList = [];
                        }
                    }
                }
            }

            Loader {
                id: thumbnailLoader
                active: false
                property bool thumbnailPrepared: mouseArea.containsMouse && CurrentWinIdList.length !== 0 && !baseView.isBusy
                property bool itemVisible: false

                property var currentWinIdList: model.CurrentWinIdList
                property var windowTitles: model.WindowTitles
                property var windowIcons: model.WindowIcons
                property bool isHorizontal: orientation == ListView.Horizontal

                onThumbnailPreparedChanged: {
                    if (thumbnailPrepared) {
                        active = true;
                    }
                }
                onItemVisibleChanged: {
                    if (!thumbnailPrepared && !itemVisible){
                        active = false;
                    }
                }
                sourceComponent: Component {
                    UkuiTaskManager.ThumbnailWindow {
                        id: thumbnailView
                        screen: baseView.screen
                        margin.bottom: 8
                        position: Items.Types.BottomLeft
                        onChildrenRegionChanged: {
                            updatePosition();
                        }

                        function updatePosition() {
                            switch(Widget.container.position) {
                            case Items.Types.Left:
                                margin.left = 8;
                                position = Items.Types.TopLeft;
                                margin.top = Math.max((mapToGlobal(Qt.point(0, mouseArea.y)).y - (height - mouseArea.height)/2
                                                        - thumbnailView.screen.geometry.y), 8);
                                break;
                            case Items.Types.Top:
                                margin.top = 8;
                                position = Items.Types.TopLeft;
                                margin.left = Math.max((mapToGlobal(Qt.point(mouseArea.x, 0)).x - (width - mouseArea.width)/2
                                                        - thumbnailView.screen.geometry.x), 8);
                                break;
                            case Items.Types.Right:
                                margin.right = 8;
                                position = Items.Types.TopRight;
                                margin.top = Math.max((mapToGlobal(Qt.point(0, mouseArea.y)).y - (height - mouseArea.height)/2
                                                        - thumbnailView.screen.geometry.y), 8);
                                break;
                            case Items.Types.Bottom:
                                margin.bottom = 8;
                                position = Items.Types.BottomLeft;
                                margin.left = Math.max((mapToGlobal(Qt.point(mouseArea.x, 0)).x - (width - mouseArea.width)/2
                                                        - thumbnailView.screen.geometry.x), 8);
                                break;
                            default:
                                break;
                            }
                        }
                    }
                }
            }

            // 非合并状态 图标+名称
            Component {
                id: applistComponent
                UkuiTaskManager.AppList {
                    height: childrenRect.height
                    width: childrenRect.width

                    itemSize: baseView.itemSize
                    isDragged: draggableItem.Drag.active
                    orientation: baseView.orientation
                    model: CurrentWinIdList
                }
            }

            // 合并状态和固定到任务栏 图标
            Component {
                id: appIconComponent
                UkuiTaskManager.AppIcon {
                    height: baseView.itemSize
                    width: baseView.itemSize

                    appBackgroud.alpha: mouseArea.containsPress ? 0.10 : mouseArea.containsMouse ? 0.05 : 0
                    appIcon.source: modelIcon
                    appIcon.scale: mouseArea.containsPress ? 0.9 : 1.0
                }
            }

        }
    }

    Component {
        id: mouseGrabImage
        Items.ThemeIcon { }
    }

    displaced: Transition {
        NumberAnimation {
            properties: "x,y"
            easing.type: Easing.OutQuad
            duration: 250
        }
    }

    add: Transition {
        NumberAnimation {
            id: addAnimation
            property: (panelPosition == 2 || panelPosition == 4) ? "y" : "x"
            from: (panelPosition == 1 || panelPosition == 2) ? -itemSize : itemSize
            to: 0
            easing.overshoot: 4; easing.amplitude: 2
            easing.type: Easing.OutBack; duration: 300
        }
    }

    remove: Transition {
        NumberAnimation {
            id: removeAnimation
            property: addAnimation.property
            easing.type: Easing.OutCubic
            from: 0; to: addAnimation.from
            duration: 300
        }
    }
}
