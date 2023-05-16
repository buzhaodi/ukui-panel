import QtQuick 2.6
import QtQuick.Layouts 1.3
import QtQuick.Controls 2.5

import org.ukui.panel.core 1.0

Item {
    id: root
    visible: true

    RowLayout {
        id : captionRow
        spacing : 0
        anchors.fill: parent
//        Layout.preferredHeight: root.height
//        Layout.fillWidth: true
        anchors.rightMargin: captionRow.spacing
        anchors.leftMargin: captionRow.spacing
        anchors.topMargin: captionRow.spacing
        anchors.bottomMargin: captionRow.spacing
        anchors.verticalCenter: root.verticalCenter

        Rectangle {
            id : iconItem
            Layout.leftMargin: 0
            height : 24
            width : 24
            color : "transparent"
            visible : true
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
            text : ukuitaskwidget.getWindowTitle()
            font.pixelSize: 12
        }
        Rectangle {
            id : closebutton
            height : 19
            width : 19
            Layout.rightMargin: 0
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

