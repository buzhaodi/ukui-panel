import QtQuick 2.12
import QtQuick.Layouts 1.12
import QtQuick.Controls 2.12
import org.ukui.taskManager.core 1.0

ListView {
    id: baseView

    height: 500
    width: 1000
    orientation: ListView.Horizontal
    spacing: 5
    model: proxyModel

    delegate: Rectangle {
        id: rect

        width: 100
        height: 100
        ToolTip.text: model.Name
        ToolTip.visible: mouseArea.containsMouse
        ToolTip.delay: 300
        color: "pink"

        ThemeIcon {
            anchors.centerIn: parent
            width: 96
            height: 96
            icon: model.Icon
        }

        MouseArea {
            id: mouseArea

            anchors.fill: parent
            hoverEnabled: true
            acceptedButtons: Qt.LeftButton | Qt.RightButton
            onClicked: {
                console.log("=====", model.Icon);
                if (mouse.button === Qt.RightButton) {
                    taskView.openMenu(model.Actions, index);
                } else {
                    if (CurrentDesktopWinIDList.length === 1)
                        taskModel.activateWindow(CurrentDesktopWinIDList[0]);

                }
            }
            onEntered: {
                viewShowTimer.start();
                viewHideTimer.stop();
            }
            onExited: {
                viewHideTimer.start();
                viewShowTimer.stop();
            }

            PauseAnimation {
                id: viewShowTimer

                duration: 300
                onFinished: {
                    if (CurrentDesktopWinIDList.length === 0)
                        return ;

                    var thumbnailPoint = mapToGlobal(width / 2, -8);
                    thumbnailView.viewPoint = thumbnailPoint;
                    thumbnailView.viewModel = CurrentDesktopWinIDList;
                    thumbnailView.show();
                }
            }

            PauseAnimation {
                id: viewHideTimer

                duration: 300
                onFinished: {
                    if (!thumbnailView.viewShow)
                        thumbnailView.hide();

                }
            }

        }

    }

}
