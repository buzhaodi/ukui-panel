import QtQuick 2.12
import QtQuick.Layouts 1.12

import org.ukui.panel.widgets 1.0
import org.ukui.panel.showdesktop 1.0

WidgetItem {
    id: root
    property bool isHorizontal: Widget.orientation == ContainerProperty.Horizontal

    Layout.fillWidth: !isHorizontal
    Layout.fillHeight: isHorizontal
    Layout.preferredHeight: isHorizontal ? height : 15
    Layout.preferredWidth: isHorizontal ? 15 : width

    Rectangle {
        anchors.left: parent.left
        anchors.top: parent.top
        width: isHorizontal ? 1 : parent.width
        height: isHorizontal ? parent.height : 1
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
