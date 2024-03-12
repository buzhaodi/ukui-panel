import QtQuick 2.15
import QtQuick.Layouts 1.15

import org.ukui.quick.widgets 1.0
import org.ukui.menu.starter 1.0
import org.ukui.quick.items 1.0
import org.ukui.quick.platform 1.0

WidgetItem {
    id: root
    property bool isHorizontal: Widget.orientation == ContainerProperty.Horizontal

    Layout.fillWidth: !isHorizontal
    Layout.fillHeight: isHorizontal
    Layout.preferredWidth: isHorizontal ? height : width
    Layout.preferredHeight: isHorizontal ? height : width

    ToolTip.text: Widget.tooltip

    MouseArea {
        anchors.fill: parent
        hoverEnabled: true

        StyleBackground {
            anchors.fill: parent
            radius: Theme.normalRadius
            useStyleTransparency: false
            paletteRole: Theme.WindowText
            alpha: parent.containsPress ? 0.16 : parent.containsMouse ? 0.08 : 0
        }

        Icon {
            anchors.centerIn: parent
            width: parent.height - 8
            height: parent.height - 8

            source: "kylin-startmenu"
            scale: parent.containsPress ? 0.95 : 1.0
        }

        StartMenuButton {
            id: startMenuButton
        }

        onClicked: {
            startMenuButton.openStartMenu();
        }

        onEntered: {
            root.ToolTip.show(root.mapToGlobal(root.x, root.y));
        }

        onExited: {
            root.ToolTip.hide();
        }
    }
}
