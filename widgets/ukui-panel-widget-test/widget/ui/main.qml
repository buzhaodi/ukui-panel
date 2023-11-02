import QtQuick 2.15
import QtQuick.Layouts 1.15

import org.ukui.panel.widgets 1.0
import org.ukui.menu.starter 1.0
import org.ukui.quick.items 1.0

WidgetItem {
    id: root
    property bool isHorizontal: Widget.orientation == ContainerProperty.Horizontal

    Layout.preferredWidth: isHorizontal ? 200 : 50
    Layout.preferredHeight: !isHorizontal ? 200 : 50

    // BlurImageTest {
    //     anchors.fill: parent
    // }
    ToolTip.text: Widget.tooltip

    MouseArea {
        anchors.fill: parent
        hoverEnabled: true

        onEntered: {
            root.ToolTip.show(root.mapToGlobal(root.x, root.y));
        }

        onExited: {
            root.ToolTip.hide();
        }
    }

    Rectangle {
        anchors.fill: parent
        color: "#407D52BF"

        DropArea {
            anchors.fill: parent
            onDropped: (drop) => {
                console.log("drop:", drop.urls, drop.text);
            }
        }
    }
}
