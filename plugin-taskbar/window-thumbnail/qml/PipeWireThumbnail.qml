/*
    SPDX-License-Identifier: LGPL-2.0-or-later
*/

import QtQuick 2.12
import QtQuick.Window 2.12
import org.ukui.windowThumbnail 1.0

Item {
    anchors.fill: parent

    PipeWireSourceItem {
        id: preview
        anchors.fill: parent
        windowUuid: thumbnailSourceItem.windowUuid
        nodeId: waylandItem.nodeId
    }

    Rectangle {
        anchors.fill: parent
        visible: !preview.hasFrame
        radius: 4
        color: "#333740"
        Text {
            anchors.centerIn: parent
            width: parent.width - 16
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            color: "#f0f2f4"
            font.pixelSize: 12
            text: thumbnailSourceItem.windowMinimized
                  ? "窗口已最小化，点击恢复"
                  : "暂未获取到窗口画面"
        }
    }

    Rectangle {
        visible: preview.hasFrame && !preview.liveFrame
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        width: cachedLabel.implicitWidth + 12
        height: 22
        radius: 4
        color: "#b030333a"
        Text {
            id: cachedLabel
            anchors.centerIn: parent
            font.pixelSize: 11
            color: "#ffffff"
            text: "最近一次预览"
        }
    }

    ScreenCastingRequest {
        id: waylandItem
        uuid: thumbnailSourceItem.windowUuid
    }
}
