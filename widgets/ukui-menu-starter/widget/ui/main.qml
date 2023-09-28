import QtQuick 2.15
import QtQuick.Layouts 1.15

import org.ukui.panel.widgets 1.0
import org.ukui.menu.starter 1.0

WidgetItem {
    id: root

    Layout.fillHeight: true
    Layout.preferredHeight: height
    Layout.preferredWidth: height

    Image {
        anchors.centerIn: parent
        width: parent.height - 8
        height: parent.height - 8

        smooth: true
        source: "file:///usr/share/icons/ukui-icon-theme-default/scalable/apps/kylin-startmenu.svg"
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
