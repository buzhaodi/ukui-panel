import QtQuick 2.15
import org.ukui.panel.publicItems 1.0

Rectangle {
    color: "transparent"

    Image{
        id: image
        width: 1600
        height: 900
        source: "file:///home/zpf/图片/wallhaven-2y9r39.png"
    }
    BlurItem{
        x: 100
        y: 100
        width: 500
        height: 500
        blurRadius: 40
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
