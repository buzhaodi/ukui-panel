import QtQuick 2.6
import QtQuick.Layouts 1.3
import QtQuick.Controls 2.5

import org.ukui.panel.core 1.0

Rectangle {
    id: root
    height: 46
    width: 200
    visible: true
    border.color : "#00FFFF"
    Component.onCompleted: {
        console.debug("caption:", caption.text);
        console.debug("captionRow.width", captionRow.width);
        console.debug("root.width=", root.width);
    }

    RowLayout {
        id : captionRow
        spacing : 0
        Layout.preferredHeight: root.height
        Layout.fillWidth: true
        anchors.rightMargin: captionRow.spacing
        anchors.leftMargin: captionRow.spacing
        anchors.topMargin: captionRow.spacing
        anchors.bottomMargin: captionRow.spacing
        anchors.verticalCenter: root.verticalCenter

        Rectangle {
            id : iconItem
            height : 24
            width : 24
            color : "transparent"
            visible : true
            anchors.verticalCenter: parent.verticalCenter
            border.color : "#FF0000"
            IconTheme{
                anchors.fill : parent
                icon : ukuitaskwidget.getWindowIcon()
            }
        }
        Label {
            id : caption
//            verticalAlignment: Qt.AlignVCenter
            elide : Text.ElideRight
            Layout.fillWidth : true
            height : parent.height
            width: root.width - 60
            text : ukuitaskwidget.getWindowTitle()
            font.pixelSize: 12
        }
        Rectangle {
            id : closebutton
            height : 19
            width : 19
            color : "transparent"
            visible : true
            border.color : "#FF0000"
            IconTheme{
                anchors.fill : parent
                iconName : "window-close-symbolic"
            }
        }
    }

}

