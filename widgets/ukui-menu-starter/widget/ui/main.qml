import QtQuick 2.15
import QtQuick.Layouts 1.15

import org.ukui.panel.widgets 1.0
import org.ukui.menu.starter 1.0

WidgetItem {
    width: 50
    height: 50

    Layout.objectName: "layout"
    Layout.fillHeight: true
    Layout.minimumHeight: height
    Layout.preferredHeight: height
    Layout.preferredWidth: width

    Rectangle {
        anchors.fill: parent
        radius: height / 2
        color: "lightblue"
    }

    MouseArea {
        anchors.fill: parent

        StartMenuButton {
            id: startMenuButton
        }

        onClicked: {
            startMenuButton.openStartMenu();
        }
    }
}
