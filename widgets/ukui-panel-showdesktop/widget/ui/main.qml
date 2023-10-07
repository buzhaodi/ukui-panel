import QtQuick 2.12
import QtQuick.Layouts 1.12

import org.ukui.panel.widgets 1.0
import org.ukui.panel.showdesktop 1.0

WidgetItem {
    id: root
    property int orientation: Widget.orientation

    Layout.fillHeight: true
    Layout.preferredHeight: height
    Layout.preferredWidth: 15

    Rectangle {
        anchors.left: parent.left
        anchors.top: parent.top
        width: root.orientation === ContainerProperty.Vertical ? parent.width : 1
        height: root.orientation === ContainerProperty.Vertical ? 1 : parent.height
        color: "#a7a7a7"
    }

    MouseArea {
        anchors.fill: parent

        ShowDesktop {
            id: showDesktop
        }

        onClicked: {
            showDesktop.showDesktop();
        }
    }
}
