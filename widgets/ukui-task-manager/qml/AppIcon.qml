import QtQuick 2.12
import QtQuick.Layouts 1.12
import org.ukui.quick.items 1.0 as UkuiItems
import org.ukui.quick.platform 1.0 as Platform

Item {
    property alias appIcon: icon
    property alias appBackgroud: backgroud

    UkuiItems.StyleBackground {
        id: backgroud
        anchors.fill: parent
        anchors.margins: 2
        useStyleTransparency: false
        paletteRole: Platform.Theme.BrightText
        radius: 8

        Rectangle {
            id: demandsAttention
            anchors.fill: parent
            color: "#FF9100"
            z: -1
            radius: 8
            visible: taskItemData.DemandsAttentionWinIdList.length > 0

            NumberAnimation on opacity {
                running: demandsAttention.visible
                loops: 4
                from: 0.25
                to: 0.6
                duration: 450
            }
        }

        UkuiItems.Icon {
            id: icon
            anchors.margins: 4
            anchors.fill: parent
            Behavior on scale {
                NumberAnimation { duration: 200 }
            }
        }
    }
    UkuiItems.StyleBackground {
        height: 4
        width: taskItemData.CurrentWinIdList ? Math.min(taskItemData.CurrentWinIdList.length * 8, 16) : 16
        radius: 2

        anchors.verticalCenter: backgroud.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        useStyleTransparency: false
        paletteRole: taskItemData.HasActiveWindow? Platform.Theme.Highlight : Platform.Theme.BrightText
        alpha: taskItemData.HasActiveWindow? 1 : 0.3
        Behavior on width {
            NumberAnimation { duration: 200 }
        }
    }
}
