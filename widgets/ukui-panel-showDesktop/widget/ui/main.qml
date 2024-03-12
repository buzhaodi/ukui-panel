import QtQuick 2.12
import QtQuick.Layouts 1.12

import org.ukui.quick.widgets 1.0
import org.ukui.panel.showDesktop 1.0
import org.ukui.quick.items 1.0
import org.ukui.quick.platform 1.0

WidgetItem {
    id: root
    property bool isHorizontal: Widget.orientation == ContainerProperty.Horizontal

    Layout.fillWidth: !isHorizontal
    Layout.fillHeight: isHorizontal
    Layout.preferredHeight: isHorizontal ? height : 15
    Layout.preferredWidth: isHorizontal ? 15 : width

    ToolTip.text: Widget.tooltip

    StyleBackground {
        anchors.left: parent.left
        anchors.top: parent.top
        width: isHorizontal ? 1 : parent.width
        height: isHorizontal ? parent.height : 1

        alpha: 0.3
        paletteRole: Theme.Light
        useStyleTransparency: false
    }

    MouseArea {
        anchors.fill: parent
        hoverEnabled: true

        StyleBackground {
            anchors.fill: parent
            useStyleTransparency: false
            paletteRole: Theme.WindowText
            alpha: parent.containsPress ? 0.16 : parent.containsMouse ? 0.08 : 0
        }

        ShowDesktop {
            id: showDesktop
        }

        onClicked: {
            showDesktop.showDesktop();
        }

        onEntered: {
            root.ToolTip.show(root.mapToGlobal(root.x, root.y));
        }

        onExited: {
            root.ToolTip.hide();
        }
    }
}
