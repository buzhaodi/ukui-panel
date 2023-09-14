import QtQuick 2.15
import QtQuick.Layouts 1.15

import org.ukui.panel.widgets 1.0
import org.ukui.menu.starter 1.0

WidgetItem {
    width: 600
    height: 600

    Layout.objectName: "layout"
    Layout.fillHeight: true
    Layout.minimumHeight: height
    Layout.preferredHeight: height
    Layout.preferredWidth: width

    BlurImageTest {
        anchors.fill: parent
    }
}
