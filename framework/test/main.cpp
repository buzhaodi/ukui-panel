#include <QGuiApplication>
#include <QApplication>
#include <QQuickView>
#include <QList>

#include "widget.h"
#include "widget-loader.h"
#include "widget-item.h"
#include "widget-config-loader.h"
#include "widget-container.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QStringList widgets;
//    widgets << "org.ukui.panel.taskmanager";
//    widgets << "org.ukui.panel.test";
    widgets << "org.ukui.menu.starter";
//    widgets << "org.ukui.panel.widget.test";
    widgets << "org.ukui.panel.taskManager";
    auto view = new QQuickView;
    view->setResizeMode(QQuickView::SizeRootObjectToView);
    view->resize(600, 600);
    view->setColor(QColor(Qt::transparent));
    view->setSource(QUrl("qrc:///main.qml"));

    UkuiPanel::WidgetContainer container("ukui-panel", "panel-0");
    QList<UkuiPanel::Widget *> widgetList;
    UkuiPanel::WidgetLoader loader;
    for (const auto &id : widgets) {
        UkuiPanel::Widget *widget = loader.loadWidget(id);
        if (!widget) {
            continue;
        }
        container.addWidget(widget);
        widgetList << widget;

        UkuiPanel::WidgetItem *widgetItem = UkuiPanel::WidgetItem::itemForWidget(widget);
        if (!widgetItem) {
            continue;
        }

        widgetItem->setParentItem(view->rootObject());
    }

    for (const auto &widget : widgetList) {
        qDebug() << "Widget main url:" << widget->content().fileUrl("Main");
        qDebug() << "Widget id:" << widget->id() << "; Has error:" << widget->hasUiError() << widget->uiError() << "\n";
    }

    view->show();

    return QGuiApplication::exec();
}
