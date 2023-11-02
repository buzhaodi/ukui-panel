import QtQuick 2.12
import QtQml.Models 2.15
import QtQuick.Layouts 1.12
import org.ukui.publicItems 1.0 as PublicItems

Item {
    id: root
    property var icon
    property var orientation
    property bool isDragged: false
    property bool isQuickLauncher: false
    property alias model: visualModel.model
    property int itemSize: 48

    signal toNormalFinished()
    signal toDraggingFinished()

    function indexAt(x,  y) {
        if (isDragged) {
            return -1;
        } else {
            return normalView.indexAt(x, y);
        }
    }
    DelegateModel {
        id: visualModel
        delegate: Package {
            Item {
                id: draggingLayout
                width: childrenRect.width
                height: childrenRect.height
                Package.name: "dragging"
                z: index
            }
            MouseArea {
                id: normalLayout
                width: childrenRect.width
                height: childrenRect.height
                Package.name: "normal"
                z: index

               acceptedButtons: Qt.NoButton
                hoverEnabled: true
            }
            PublicItems.StyleBackground {
                id: visualDelegate
                width: viewLayout.width
                height: root.itemSize

                useStyleTransparency: false
                paletteRole: normalLayout.containsMouse ? PublicItems.Theme.BrightText : PublicItems.Theme.Base
                alpha: isQuickLauncher ? 0 : (normalLayout.containsMouse ? 0.05 : 0.65)
                border.width: isQuickLauncher ? 0 : 1
                borderColor: PublicItems.Theme.BrightText
                borderAlpha: 0.15
                radius: 8
                state: root.isDragged ? "dragging" : "normal"

                states: [
                    State {
                        name: "normal"
                        ParentChange { target: visualDelegate; parent: normalLayout; x: 0; y: 0 }
                        PropertyChanges { target: visualDelegate; width: viewLayout.width }
                    },
                    State {
                        name: "dragging"
                        ParentChange { target: visualDelegate; parent: draggingLayout; x: 0; y: 0 }
                        PropertyChanges { target: root; width: 48 }
                        PropertyChanges { target: visualDelegate; width: 48 }
                    }
                ]
                transitions: [
                    Transition {
                        to: "normal"
                        SequentialAnimation {
                            ParallelAnimation {
                                ParentAnimation {
                                    target: visualDelegate
                                    NumberAnimation { target: visualDelegate; properties: "x,y"; duration: 250 }
                                }
                                NumberAnimation { properties: "width"; duration: 250 }
                            }

                            ScriptAction {
                                script: root.toNormalFinished();
                            }
                        }
                    },
                    Transition {
                        to: "dragging"
                        SequentialAnimation {
                            ParallelAnimation {
                                ParentAnimation {
                                    target: visualDelegate
                                    NumberAnimation { target: visualDelegate; properties: "x,y"; duration: 250 }
                                }
                                NumberAnimation { properties: "width"; duration: 250 }
                            }
                            ScriptAction {
                                script: root.toDraggingFinished();
                            }
                        }
                    }
                ]

                Rectangle {
                    id: demandsAttention
                    anchors.fill: parent
                    color: "#FF9100"
                    radius: 8
                    visible: demandsAttentionWinIdList.includes(modelData)

                    NumberAnimation on opacity {
                        running: demandsAttention.visible
                        loops: 4
                        from: 0.25
                        to: 0.6
                        duration: 450
                    }
                }

                RowLayout {
                    id: viewLayout
                    height: parent.height
                    spacing: 0
                    onChildrenRectChanged: width = childrenRect.width
                    z: 1

                    PublicItems.ThemeIcon {
                        id: themeicon
                        Layout.margins: 4
                        Layout.preferredWidth: height
                        Layout.maximumWidth: height
                        Layout.fillHeight: true

                        source: icon
                        Behavior on scale {
                            NumberAnimation { duration: 200 }
                        }
                    }

                    PublicItems.StyleText {
                        id: text
                        Layout.preferredWidth: implicitWidth
                        Layout.maximumWidth: 192
                        Layout.fillHeight: true
                        Layout.rightMargin: 8
                        visible: !root.isDragged && orientation === ListView.Horizontal && !root.isQuickLauncher

                        text: taskManager.windowTitle(modelData)
                        verticalAlignment: Text.AlignVCenter
                        horizontalAlignment: Text.AlignLeft
                        elide: Text.ElideRight
                    }
                }
            }
        }
    }

    ListView {
        id: normalView
        width: contentWidth
        height: contentHeight
        orientation: root.orientation
        model: visualModel.parts.normal

        interactive: false
        spacing: 8
    }

    Item {
        width: childrenRect.width
        height: childrenRect.height
        Repeater {
            model: visualModel.parts.dragging
        }
    }
}

