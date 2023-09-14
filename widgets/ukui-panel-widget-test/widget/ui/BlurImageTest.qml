import QtQuick 2.15
import org.ukui.panel.publicItems 1.0

Rectangle {
    color: "transparent"

    Image {
        id: image
        width: 1600
        height: 900
        source: "file:///usr/share/backgrounds/2-openkylin.jpg"
    }
    BlurItem {
        x: 100
        y: 100
        width: 500
        height: 500
        radius: 40
        samples: 81
        source: image
        Drag.active: dragArea.drag.active
        MouseArea {
            id: dragArea
            anchors.fill: parent
            drag.target: parent
        }
    }
}
