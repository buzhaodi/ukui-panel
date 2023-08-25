

#include <QGuiApplication>
#include <QQuickView>

#include "widget-loader.h"
#include "widget-item.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    UkuiPanel::WidgetLoader loader;
    UkuiPanel::Widget *widget = loader.loadWidget("org.ukui.panel.taskmanager");
    if (!widget) {
        return 0;
    }

    UkuiPanel::WidgetItem *widgetItem = UkuiPanel::WidgetItem::itemForWidget(widget);

    if (!widgetItem) {
        return 0;
    }


    QQuickView *view = new QQuickView;
    view->setResizeMode(QQuickView::SizeRootObjectToView);
    view->resize(600, 600);
    view->setSource(QUrl("qrc:///main.qml"));

    widgetItem->setParentItem(view->rootObject());

    view->show();

    qDebug() << "widget:" << widget->content().fileUrl("Main");
    qDebug() << "widgetItem:" << widgetItem->property("widget");
    qDebug() << "widget:" << widget->property("widgetItem");
    qDebug() << "widget:" << QUrl("qrc:///main.qml");

    return QGuiApplication::exec();
}
