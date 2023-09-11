

#include <QGuiApplication>
#include <QQuickView>

#include "widget.h"
#include "widget-loader.h"
#include "widget-item.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    QStringList widgets;
//    widgets << "org.ukui.panel.taskmanager";
//    widgets << "org.ukui.panel.test";

    auto view = new QQuickView;
    view->setResizeMode(QQuickView::SizeRootObjectToView);
    view->resize(600, 600);
    view->setColor(QColor(Qt::transparent));
    view->setSource(QUrl("qrc:///main.qml"));

    UkuiPanel::WidgetLoader loader;
    for (const auto &id : widgets) {
        UkuiPanel::Widget *widget = loader.loadWidget(id);
        if (!widget) {
            return 0;
        }

        UkuiPanel::WidgetItem *widgetItem = UkuiPanel::WidgetItem::itemForWidget(widget);
        if (!widgetItem) {
            return 0;
        }

        widgetItem->setParentItem(view->rootObject());

        qDebug() << "Main Url:" << widget->content().fileUrl("Main");
        qDebug() << "WidgetItem:" << widgetItem->property("widget") << widgetItem->parent();
    }

    view->show();

    return QGuiApplication::exec();
}
