import QtQuick 2.12
ListView {
    id: mprisView
    width: 100
    height: 100
    clip: true
    model: mprisModel
    delegate: Rectangle {
        width: 100
        height: 100
        Text {
            width: 100
            height: 100
            text: model.Identity
            elide: Text.ElideRight
            verticalAlignment: Text.AlignVCenter
        }
    }
}