import QtQuick 2.12
import QtQuick.Layouts 1.12
import org.ukui.windowThumbnail 1.0

Item {
    id: thumbnailSourceItem
    Layout.fillWidth: true
    Layout.fillHeight: true
    clip: true
    property var winId: ""
    property string desktopEntry: ""
    WindowThumbnailMprisModel {
        id: mprisModel
        winID: thumbnailSourceItem.winId
    }
    Loader {
        id: thumbnailLoader
        active: Number.isInteger(thumbnailSourceItem.winId)
            && !windowThumbnailConfig.pipewireThumbnailEnable
            && windowThumbnailConfig.realTimeThumbnailEnable
            && mprisModel.count <= 0
        visible: active
        anchors.fill: parent

        Component {
            id: x11Thumbnail
            XWindowThumbnail {
                Layout.fillWidth: true
                Layout.fillHeight: true
                winId: thumbnailSourceItem.winId
            }
        }
        sourceComponent: x11Thumbnail;
    }
    Loader {
        id: pipeWireLoader
        active: Number.isInteger(thumbnailSourceItem.winId)
            && windowThumbnailConfig.pipewireThumbnailEnable
            && windowThumbnailConfig.enableRealTimeThumbnail
            && mprisModel.count <= 0
        visible: active
        anchors.fill: parent
        asynchronous: true
        Layout.fillWidth: true
        Layout.fillHeight: true
        source: "PipeWireThumbnail.qml"
    }
    Loader {
        id: mprisLoader
        active: mprisModel.count > 0
        visible: active
        anchors.fill: parent
        asynchronous: true
        Layout.fillWidth: true
        Layout.fillHeight: true
        source: "MprisPlayerThumbnail.qml"
    }
}