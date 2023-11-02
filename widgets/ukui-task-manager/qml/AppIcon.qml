import QtQuick 2.12
import QtQuick.Layouts 1.12
import org.ukui.publicItems 1.0 as PublicItems

Item {
    property alias appIcon: icon
    property alias appBackgroud: backgroud

    PublicItems.StyleBackground {
        id: backgroud
        anchors.fill: parent
        anchors.margins: 2
        useStyleTransparency: false
        paletteRole: PublicItems.Theme.BrightText
        radius: 8

        Rectangle {
            id: demandsAttention
            anchors.fill: parent
            color: "#FF9100"
            z: -1
            radius: 8
            visible: demandsAttentionWinIdList.length > 0

            NumberAnimation on opacity {
                running: demandsAttention.visible
                loops: 4
                from: 0.25
                to: 0.6
                duration: 450
            }
        }

        PublicItems.ThemeIcon {
            id: icon
            anchors.margins: 4
            anchors.fill: parent
            Behavior on scale {
                NumberAnimation { duration: 200 }
            }
        }
    }
    PublicItems.StyleBackground {
        height: 4
        width: Math.min(currentWinIdList.length * 8, 16)
        radius: 2

        anchors.verticalCenter: backgroud.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        useStyleTransparency: false
        paletteRole: PublicItems.Theme.Highlight
        Behavior on width {
            NumberAnimation { duration: 200 }
        }
    }
}


