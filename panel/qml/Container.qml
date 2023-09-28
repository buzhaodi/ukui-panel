import QtQuick 2.15
import QtQml.Models 2.15
import QtQuick.Layouts 1.15

import org.ukui.panel.widgets 1.0
import org.ukui.panel.container 1.0

WidgetContainerItem {
    id: containerItem
    property int orientation: WidgetContainer.orientation

    onParentChanged: {
        anchors.fill = parent
    }

    WidgetContainer.onWidgetAdded: (widget) => {
        let widgetItem = containerItem.widgetItemForWidget(widget);
        if (widgetItem == null) {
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

    GridLayout {
        id: mainLayout
        anchors.fill: parent
        rows: (containerItem.orientation === ContainerProperty.Horizontal) ? 1 : widgetModel.count
        columns: (containerItem.orientation === ContainerProperty.Horizontal) ? widgetModel.count : 1
        rowSpacing: 0
        columnSpacing: 0

        Repeater {
            id: repeater
            model: widgetModel
            delegate: widgetLoaderComponent
        }
    }

    Component {
        id: widgetLoaderComponent

        Rectangle {
            id: widgetParent
            color: "#DAE3E6CC"

            property int index: model.index
            property Item widgetItem: model.widgetItem

            Layout.fillWidth: widgetItem && ((containerItem.orientation === ContainerProperty.Horizontal) ? widgetItem.Layout.fillWidth : widgetItem.Layout.fillHeight)
            Layout.fillHeight: widgetItem && ((containerItem.orientation === ContainerProperty.Horizontal) ? widgetItem.Layout.fillHeight : widgetItem.Layout.fillWidth)

            Layout.minimumWidth: widgetItem ? ((containerItem.orientation === ContainerProperty.Horizontal) ? widgetItem.Layout.minimumWidth : widgetItem.Layout.minimumHeight) : -1
            Layout.minimumHeight: widgetItem ? ((containerItem.orientation === ContainerProperty.Horizontal) ? widgetItem.Layout.minimumHeight : widgetItem.Layout.minimumWidth) : -1

            Layout.maximumWidth: widgetItem ? ((containerItem.orientation === ContainerProperty.Horizontal) ? widgetItem.Layout.maximumWidth : widgetItem.Layout.maximumHeight) : -1
            Layout.maximumHeight: widgetItem ? ((containerItem.orientation === ContainerProperty.Horizontal) ? widgetItem.Layout.maximumHeight : widgetItem.Layout.maximumWidth) : -1

            Layout.preferredWidth: widgetItem ?
                ((containerItem.orientation === ContainerProperty.Horizontal) ? widgetItem.Layout.preferredWidth : widgetItem.Layout.preferredHeight) :
                (containerItem.orientation === ContainerProperty.Horizontal) ? mainLayout.height : mainLayout.width
            Layout.preferredHeight: widgetItem ?
                ((containerItem.orientation === ContainerProperty.Horizontal) ? widgetItem.Layout.preferredHeight : widgetItem.Layout.preferredWidth) :
                (containerItem.orientation === ContainerProperty.Horizontal) ? mainLayout.height : mainLayout.width

            onWidgetItemChanged: {
                if (widgetItem) {
                    widgetItem.parent = widgetParent
                    widgetItem.anchors.fill = widgetParent
                }
            }
        }
    }
}
