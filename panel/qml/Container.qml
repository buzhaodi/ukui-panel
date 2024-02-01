import QtQuick 2.15
import QtQml.Models 2.15
import QtQuick.Layouts 1.15

import org.ukui.quick.widgets 1.0
import org.ukui.quick.container 1.0
import org.ukui.quick.items 1.0
import org.ukui.quick.platform 1.0

WidgetContainerItem {
    id: containerItem
    property int orientation: WidgetContainer.orientation
    property bool isHorizontal: orientation === ContainerProperty.Horizontal

    onParentChanged: {
        anchors.fill = parent
    }

    WidgetContainer.onWidgetAdded: (widget) => {
        let widgetItem = containerItem.widgetItemForWidget(widget);
        if (!widgetItem) {
            return;
        }

        let data = {
            widgetItem: widgetItem
        };
        widgetModel.append(data);
    }

    ListModel {
        id: widgetModel
    }

    StyleBackground {
        anchors.fill: parent
        borderColor: Theme.ButtonText
        borderAlpha: 0.25
        border.width: 1
        radius: containerItem.WidgetContainer.radius

        GridLayout {
            id: mainLayout
            anchors.fill: parent
            anchors.margins: 2
            anchors {
                leftMargin: containerItem.WidgetContainer.padding.left
                topMargin: containerItem.WidgetContainer.padding.top
                rightMargin: containerItem.WidgetContainer.padding.right
                bottomMargin: containerItem.WidgetContainer.padding.bottom
            }

            rows: containerItem.isHorizontal ? 1 : widgetModel.count
            columns: containerItem.isHorizontal ? widgetModel.count : 1
            rowSpacing: 4
            columnSpacing: 4

            Repeater {
                id: repeater
                model: widgetModel
                delegate: widgetLoaderComponent
            }
        }

        Component {
            id: widgetLoaderComponent

            Item {
                id: widgetParent
                clip: true

                property int index: model.index
                property Item widgetItem: model.widgetItem

                function computeFillWidth(w) {
                    return w < 0 ? mainLayout.width : Math.min(w, mainLayout.width);
                }

                function computeFillHeight(h) {
                    return h < 0 ? mainLayout.height : Math.min(h, mainLayout.height);
                }

                Layout.fillWidth: widgetItem && widgetItem.Layout.fillWidth
                Layout.fillHeight: widgetItem && widgetItem.Layout.fillHeight

                Layout.minimumWidth: widgetItem ? computeFillWidth(widgetItem.Layout.minimumWidth) : mainLayout.width
                Layout.minimumHeight: widgetItem ? computeFillHeight(widgetItem.Layout.minimumHeight) : mainLayout.height

                Layout.maximumWidth: widgetItem ? computeFillWidth(widgetItem.Layout.maximumWidth) : mainLayout.width
                Layout.maximumHeight: widgetItem ? computeFillHeight(widgetItem.Layout.maximumHeight) : mainLayout.height

                Layout.preferredWidth: widgetItem ? computeFillWidth(widgetItem.Layout.preferredWidth) : mainLayout.width
                Layout.preferredHeight: widgetItem ? computeFillHeight(widgetItem.Layout.preferredHeight) : mainLayout.height

                onWidgetItemChanged: {
                    if (widgetItem) {
                        widgetItem.parent = widgetParent
                        widgetItem.anchors.fill = widgetParent
                    }
                }
            }
        }
    }
}
