import QtQuick 2.15
import QtQuick.Layouts 1.15

import org.ukui.quick.widgets 1.0
import org.ukui.menu.starter 1.0
import org.ukui.quick.items 1.0
import org.ukui.quick.platform 1.0

WidgetItem {
    id: root
    property bool isHorizontal: Widget.orientation == Types.Horizontal

    Layout.fillWidth: !isHorizontal
    Layout.fillHeight: isHorizontal
    Layout.preferredWidth: isHorizontal ? height : width
    Layout.preferredHeight: isHorizontal ? height : width

    MouseArea {
        anchors.fill: parent
        hoverEnabled: true

        StyleBackground {
            anchors.fill: parent
            radius: Theme.normalRadius
            useStyleTransparency: false
            paletteRole: Theme.WindowText
            alpha: parent.containsPress ? 0.16 : parent.containsMouse ? 0.08 : 0
            Tooltip {
                id: tooltip
                anchors.fill: parent
                mainText: Widget.tooltip
                posFollowCursor: false
                location: {
                    switch(Widget.container.position) {
                        case Types.Bottom:
                            return Dialog.BottomEdge;
                        case Types.Left:
                            return Dialog.LeftEdge;
                        case Types.Top:
                            return Dialog.TopEdge;
                        case Types.Right:
                            return Dialog.RightEdge;
                    }
                }
                margin: 6
            }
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
    }

    Widget.actions: [
        Action {
            iconName: "terminal"
            text: qsTr("Open Terminal")
            onTriggered: function () {
                AppLauncher.launchApp("/usr/share/applications/mate-terminal.desktop");
            }
        },
        Action {
            iconName: "applications-system-symbolic"
            text: qsTr("Control Center")
            onTriggered: function () {
                AppLauncher.launchApp("/usr/share/applications/ukui-control-center.desktop");
            }
        }
    ]
}
