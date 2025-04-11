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

import QtQuick 2.12
import QtQml.Models 2.15
import QtQuick.Layouts 1.12
import org.ukui.quick.items 1.0 as UkuiItems
import org.ukui.quick.platform 1.0 as Platform
import org.ukui.panel.taskManager 1.0 as UkuiTaskManager

Item {
    id: root
    property alias model: visualModel.model
    property bool isHorizontal: orientation === ListView.Horizontal
    property alias spacing: normalView.spacing
    property int itemSize: 48
    property int itemMargin: 4

    signal toNormalFinished()
    signal toDraggingFinished()
    signal requestThumbnailView(bool show, TaskItemData data, Item item)

    function indexAt(x,  y) {
        let idx = normalView.normalViewItemIdx(x, y, normalView.spacing/2, true);
        if (idx === -1) {
            idx = normalView.normalViewItemIdx(x, y, normalView.spacing/2, false);
        }
        return idx;
    }

    function updateIconGeometry() {
        for (var i = 0; i < visualModel.count; i++) {
            let item = repeater.itemAt(i);
            if (item) {
                Platform.WindowManager.setMinimizedGeometry(model[i], item);
            }
        }
    }

    DelegateModel {
        id: visualModel
        delegate: Item {
            width: isHorizontal ? visualDelegate.width : root.itemSize
            height: isHorizontal ? root.itemSize : visualDelegate.height
            UkuiItems.DtThemeBackground {
                id: visualDelegate
                width: viewLayout.width
                height: root.itemSize - itemMargin*2
                anchors.verticalCenter: parent.verticalCenter
                anchors.horizontalCenter: parent.horizontalCenter

                useStyleTransparency: false
                backgroundColor: normalLayout.containsPress ? Platform.GlobalTheme.kComponentAlphaClick :
                                                              normalLayout.containsMouse ? Platform.GlobalTheme.kComponentAlphaHover :
                                                                                           Platform.GlobalTheme.kComponentAlphaNormal
                radius: Platform.GlobalTheme.kRadiusNormal


                RowLayout {
                    id: viewLayout
                    height: parent.height
                    spacing: 0
                    onChildrenRectChanged: width = childrenRect.width
                    z: 1

                    UkuiItems.Icon {
                        id: themeicon
                        Layout.margins: 4
                        Layout.preferredWidth: height
                        Layout.maximumWidth: height
                        Layout.fillHeight: true
                        source: taskItemData.WindowIcons[modelData]
                        Behavior on scale {
                            NumberAnimation { duration: 200 }
                        }
                    }

                    UkuiItems.DtThemeText {
                        id: text
                        Layout.preferredWidth: text.implicitWidth
                        Layout.maximumWidth: 192
                        Layout.fillHeight: true
                        Layout.rightMargin: 8
                        visible: isHorizontal

                        text: (taskItemData.WindowTitles[modelData] === undefined) ? "" : taskItemData.WindowTitles[modelData]
                        textColor: Platform.GlobalTheme.kFontPrimary
                        verticalAlignment: Text.AlignVCenter
                        horizontalAlignment: Text.AlignLeft
                        elide: Text.ElideRight
                        fontSizeMode: Text.VerticalFit
                    }
                }

                MouseArea {
                    id: normalLayout
                    anchors.fill: parent
                    acceptedButtons: Qt.NoButton
                    hoverEnabled: true

                    TaskItemData {
                        id: singleItemData
                        windowIdList: [modelData]
                        windowIcons:  taskItemData.WindowIcons
                        windowTitles: taskItemData.WindowTitles
                    }

                    onContainsMouseChanged: {
                        requestThumbnailView(containsMouse, singleItemData, this);
                    }

                    onClicked: {
                        taskItemClicked(modelData);
                    }
                }

                Rectangle {
                    id: demandsAttention
                    anchors.fill: parent
                    color: "#FF9100"
                    radius: 8
                    visible: taskItemData.DemandsAttentionWinIdList.includes(modelData)

                    NumberAnimation on opacity {
                        running: demandsAttention.visible
                        loops: 4
                        from: 0.25
                        to: 0.6
                        duration: 450
                    }
                }
            }
        }
    }

    Grid {
        id: normalView
        width: childrenRect.width
        height: childrenRect.height
        rows: isHorizontal ? 1 : visualModel.count
        columns: isHorizontal ? visualModel.count : 1
        Repeater {
            id: repeater
            model: visualModel
        }
        function indexAtPosition(x, y) {
            for (let i = 0; i < visualModel.count; ++i) {
                let item = repeater.itemAt(i);
                let point = item.mapFromItem(root, Qt.point(x, y));
                if (item.contains(point)) {
                    return i;
                }
            }
            return -1;
        }
        function normalViewItemIdx(x, y, offset, forward) {
            if (isHorizontal) {
                return normalView.indexAtPosition(forward ? x - offset : x + offset, y);
            } else {
                return normalView.indexAtPosition(x, forward ? y - offset : y + offset);
            }
        }
    }
}
