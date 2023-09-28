import QtQuick 2.15
import QtQuick.Layouts 1.15

import org.ukui.panel.widgets 1.0
import org.ukui.menu.starter 1.0

WidgetItem {
    Layout.objectName: "layout"
    Layout.fillHeight: true
    Layout.preferredWidth: 200

    // BlurImageTest {
    //     anchors.fill: parent
    // }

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
