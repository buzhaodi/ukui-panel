import QtQuick 2.12
import QtQml.Models 2.12
import QtQuick.Layouts 1.12
import QtQuick.Controls 2.12
import org.ukui.taskManager.core 1.0

ListView {
    id: baseView

    property int dragStartIndex: 0
    property bool isBusy: false
    height: 500
    width: 1000
    interactive: false
    orientation: ListView.Horizontal
    spacing: 5

    model: DelegateModel {
        id: visualModel

        model: proxyModel

        delegate: DropArea {
            id: dropArea

            property int order: DelegateModel.itemsIndex

            width: 100
            height: 100
            onEntered: {
                visualModel.items.move(drag.source.draggableOrder, dropArea.order);
            }

            Rectangle {
                id: rect

                width: 100
                height: 100
                ToolTip.text: model.Name
                ToolTip.visible: mouseArea.containsMouse
                ToolTip.delay: 300
                color: "pink"

                Item {
                    id: draggableItem
                    property int draggableOrder: dropArea.order
                    width: 100
                    height: 100
                    Drag.active: mouseArea.drag.active
                    Drag.hotSpot.x: icon.width / 2
                    Drag.hotSpot.y: icon.height / 2
                    Drag.onActiveChanged: {
                        if (Drag.active) {
                            draggableItem.parent = baseView;
                        }
                        else {
                            iconResetAnimation.start();
                        }
                    }

                    ThemeIcon {
                        id: icon

                        width: 96
                        height: 96
                        icon: model.Icon
                        anchors.centerIn: parent
                    }

                    MouseArea {
                        id: mouseArea
                        property point mousePressPoint: Qt.point(0, 0)
                        anchors.fill: parent
                        hoverEnabled: true
                        acceptedButtons: Qt.LeftButton | Qt.RightButton

                        drag.threshold: 50
                        drag.target: baseView.isBusy ? draggableItem : null

                        onPressed: {
                            baseView.isBusy = true;
                            baseView.dragStartIndex = draggableItem.draggableOrder;
                        }

                        onReleased: {
                            baseView.isBusy = false;
                            iconResetAnimation.start();
                        }

                        onClicked: {
                            if (mouse.button === Qt.RightButton) {
                                taskView.openMenu(model.Actions, index);
                            } else {
                                if (CurrentDesktopWinIDList.length === 1) {
                                    taskModel.activateWindow(CurrentDesktopWinIDList[0]);
                                }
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
                    }

                }
                // *********Animation*********

                ParallelAnimation {
                    id: iconResetAnimation

                    onFinished: {
                        draggableItem.parent = rect;
                        draggableItem.x = 0;
                        draggableItem.y = 0;
                        proxyModel.setOrder(visualModel.model.index(baseView.dragStartIndex, 0), dropArea.order);
                    }

                    NumberAnimation {
                        target: draggableItem
                        property: "x"
                        to: dropArea.x
                        easing.type: Easing.OutQuad
                        duration: 300
                    }

                    NumberAnimation {
                        target: draggableItem
                        property: "y"
                        to: dropArea.y
                        easing.type: Easing.OutQuad
                        duration: 300
                    }

                }

                PauseAnimation {
                    id: viewShowTimer

                    duration: 500
                    onFinished: {
                        if (CurrentDesktopWinIDList.length === 0) {
                            return;
                        }

                        if (baseView.isBusy) {
                            return;
                        }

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
                        if (!thumbnailView.viewShow) {
                            thumbnailView.hide();
                        }
                    }
                }

            }

        }

    }

    displaced: Transition {
        NumberAnimation {
            properties: "x,y"
            easing.type: Easing.OutQuad
            duration: 200
        }
    }
}
