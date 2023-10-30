import QtQuick 2.12
import QtQuick.Layouts 1.12
import org.ukui.publicItems 1.0 as PublicItems

Item {
    property alias appIcon: icon
    property alias appBackgroud: backgroud
    property alias appStateTip: stateTip
    PublicItems.StyleBackground {
        id: backgroud
        anchors.fill: parent
        anchors.margins: 2
        useStyleTransparency: false
        paletteRole: PublicItems.Theme.BrightText
        radius: 8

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
        id: stateTip
        height: 4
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


