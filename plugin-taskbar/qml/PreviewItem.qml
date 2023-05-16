import QtQuick 2.6
import QtQuick.Layouts 1.1
import QtGraphicalEffects 1.0
import QtQml.Models 2.2

import org.ukui.panel.core 1.0
import org.kde.plasma.core 2.0 as PlasmaCore
Item {
    id: root
    signal sendWinId()
    signal sendMoveEntered()
    signal sendMoveLeaved()
    signal sendRightButtonClicked()

    anchors.fill: parent
    visible: true
    activeFocusOnTab: true
    focus: true
    enabled: true

    ColumnLayout {
        id : previewLayout
        spacing : 0
        anchors.fill : parent

        TitleComponent{
            height: 40
            Layout.fillWidth: true
            visible: true
        }

        Item {
            id : previewArea
            Layout.fillWidth: true
            Layout.fillHeight: true
            // 缩略图
            PlasmaCore.WindowThumbnail {
                id: tmpWindowThumbnail
                objectName: "tmpWindowThumbnail"
                anchors.fill: parent
                visible: true
                enabled: true

                winId: tmpWindowThumbnail.winId
            }
        }
    }

    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        onClicked: {
            // TODO:
            if (mouse.button == Qt.LeftButton) {
                console.log("left mouse button");
                root.sendWinId()
            }
            if (mouse.button == Qt.RightButton) {
                console.log("right mouse button");
                root.sendRightButtonClicked()
            }
        }

        onExited: {
            console.log("leave qml..");
            root.sendMoveLeaved()
        }

        //ljlj 只在光标进入后执行一次
        hoverEnabled: true
        onEntered: {
            console.log("enter qml..");
            console.debug("temp_width=",root.width);
            console.debug("temp_height=",root.height);
            console.debug("tmpWindowThumbnail=",tmpWindowThumbnail.width);
            console.debug("tmpWindowThumbnail=",tmpWindowThumbnail.height);
            root.sendMoveEntered()
        }
    }
}

