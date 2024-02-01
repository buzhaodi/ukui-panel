import QtQuick 2.15
import QtQuick.Layouts 1.15

import org.ukui.quick.widgets 1.0
import org.ukui.panel.taskView 1.0
import org.ukui.quick.items 1.0
import org.ukui.quick.platform 1.0

WidgetItem {
    id: root
    property bool isHorizontal: Widget.orientation == ContainerProperty.Horizontal

    Layout.fillWidth: !isHorizontal
    Layout.fillHeight: isHorizontal
    Layout.preferredWidth: isHorizontal ? childrenRect.width : width
    Layout.preferredHeight: isHorizontal ? height : childrenRect.height

    ToolTip.text: Widget.tooltip

    StyleBackground {
        id: backGround
        anchors.centerIn: parent
        width: root.isHorizontal? icon.width  + 8 : parent.width
        height: root.isHorizontal? parent.height : icon.height + 8
        radius: 8
        paletteRole: Theme.BrightText
        useStyleTransparency: false
        alpha: mouseArea.containsPress ? 0.10 : mouseArea.containsMouse ? 0.05 : 0
        ThemeIcon {
            id: icon
            anchors.centerIn: parent
            width: root.isHorizontal? height : parent.width - 8
            height: root.isHorizontal? parent.height - 8 : width
            source: "ukui-taskview-black-symbolic"
            mode: Icon.AutoHighlight
            scale: mouseArea.containsPress ? 0.9 : 1.0
        }
    }
    MouseArea {
        id: mouseArea
        anchors.fill: backGround
        hoverEnabled: true

        TaskViewButton {
            id: taskviewButton
        }

        onClicked: {
            taskviewButton.showTaskView();
        }

        onEntered: {
            root.ToolTip.show(root.mapToGlobal(root.x, root.y));
        }

        onExited: {
            root.ToolTip.hide();
        }
    }
}
