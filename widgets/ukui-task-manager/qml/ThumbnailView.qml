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
import org.ukui.windowThumbnail 1.0
import org.ukui.quick.items 1.0

MouseArea {
    width: childrenRect.width
    height: childrenRect.height
    hoverEnabled: true

    onEntered: {
        thumbnailView.viewVisible = true;
    }

    onExited: {
        thumbnailView.viewVisible = false;
    }

    ListView {
        width: childrenRect.width
        height: 200
        interactive: false
        orientation: ListView.Horizontal
        spacing: 20

        onChildrenRectChanged: {
            thumbnailView.width = childrenRect.width
        }

        model: thumbnailView.viewModel
        delegate: MouseArea {
            width: 300
            height: 200
            hoverEnabled: true
            acceptedButtons: Qt.LeftButton | Qt.RightButton

            function activateWindowView() {
                var winIds = [modelData, String(thumbnailView.winId)];
                if (thumbnailView.menuVisible || containsMouse) {
                    taskModel.activateWindowView(winIds);
                } else {
                    taskModel.activateWindowView("");
                }
            }
            onContainsMouseChanged: activateWindowView()

            onClicked: {
                if (mouse.button === Qt.RightButton) {
                    thumbnailView.openMenu(modelData);
                } else {
                    taskModel.activateWindow(modelData);
                }
            }

            ColumnLayout {
                anchors.fill: parent
                RowLayout {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 32
                    Layout.maximumHeight: 32
                    visible: windowThumbnail.thumbnailMprisModel.count <= 0

                    ThemeIcon {
                        Layout.preferredHeight: 32
                        Layout.preferredWidth: 32
                        source: taskModel.windowIcon(modelData)
                    }
                    Text {
                        Layout.fillHeight: true
                        Layout.fillWidth: true
                        text: taskModel.windowTitle(modelData)
                        elide: Text.ElideRight
                        verticalAlignment: Text.AlignVCenter
                    }
                }
                WindowThumbnail {
                    id: windowThumbnail
                    // Layout.fillWidth: true
                    // Layout.fillHeight: true
                    Layout.preferredHeight: childrenRect.height
                    Layout.preferredWidth: childrenRect.width

                    winId: thumbnailView.visible ? modelData : ""
                }

            }
        }
    }
}
