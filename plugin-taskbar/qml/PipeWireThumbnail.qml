import QtQuick 2.15
import QtQuick.Window 2.15

import org.ukui.panel.taskmanager 0.1 as TaskManager

Item {
    property alias windowUuid: waylandItem.uuid

    anchors.fill: parent

    TaskManager.PipeWireSourceItem {
        visible: waylandItem.nodeId > 0
        nodeId: waylandItem.nodeId
        onNodeIdChanged : console.debug("onNodeIdChanged nodeId is ", waylandItem.nodeId)


        anchors.fill: parent

        TaskManager.ScreencastingRequest {
            id: waylandItem
            uuid: ""
        }
    }
}
