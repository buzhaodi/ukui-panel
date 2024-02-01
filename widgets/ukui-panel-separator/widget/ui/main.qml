import QtQuick 2.15
import QtQuick.Layouts 1.15

import org.ukui.quick.widgets 1.0
import org.ukui.quick.items 1.0
import org.ukui.quick.platform 1.0

WidgetItem {
    id: root
    property bool isHorizontal: Widget.orientation == ContainerProperty.Horizontal

    Layout.fillWidth: !isHorizontal
    Layout.fillHeight: isHorizontal
    Layout.preferredWidth: isHorizontal ? 1 : width
    Layout.preferredHeight: isHorizontal ? height : 1

    StyleBackground {
        useStyleTransparency: false
        alpha: 0.3
        paletteRole: Theme.ButtonText

        anchors.centerIn: parent
        // anchors.fill: parent

        width: root.isHorizontal ? parent.width : parent.width * 0.5
        height: root.isHorizontal ? parent.height * 0.5 : parent.height

        // anchors.leftMargin: root.isHorizontal ? 0 : 8
        // anchors.rightMargin: root.isHorizontal ? 0 : 8
        //
        // anchors.topMargin: root.isHorizontal ? 8 : 0
        // anchors.bottomMargin: root.isHorizontal ? 8 : 0
    }
}
