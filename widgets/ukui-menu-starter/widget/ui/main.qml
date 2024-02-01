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

    Image {
        anchors.centerIn: parent
        width: parent.height - 8
        height: parent.height - 8

        smooth: true
        source: "file:///usr/share/icons/ukui-icon-theme-default/scalable/apps/kylin-startmenu.svg"
    }

    MouseArea {
        anchors.fill: parent
        hoverEnabled: true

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
