
#include "widget-item.h"
#include "widget-item-engine.h"
#include "widget-item-context.h"

#include <QHash>
#include <qqml.h>

#include <mutex>

std::once_flag flag;

using namespace UkuiPanel;

namespace UkuiPanel {

class WidgetItemPrivate
{
public:
    static QHash<Widget*, WidgetItem*> s_widgetItems;
};

QHash<Widget*, WidgetItem*> WidgetItemPrivate::s_widgetItems = QHash<Widget*, WidgetItem*>();

}

// 注册类型信息
void WidgetItem::registerTypes()
{
    const char *uri = "org.ukui.panel.widgets";
    qmlRegisterType<WidgetItem>(uri, 1, 0, "WidgetItem");
}

WidgetItem *WidgetItem::itemForWidget(Widget *widget)
{
    if (!widget) {
        return nullptr;
    }

    if (WidgetItemPrivate::s_widgetItems.contains(widget)) {
        return WidgetItemPrivate::s_widgetItems.value(widget);
    }

    std::call_once(flag, [] {
        WidgetItem::registerTypes();
    });

    auto itemEngine = new WidgetItemEngine(widget);
    itemEngine->setSource(widget->content().fileUrl("Main"));

    // TODO: 父子组件
    // qDebug() << "itemForWidget:" << widgetItem->metaObject() << &WidgetItem::staticMetaObject << widgetItem->metaObject()->className();
    auto widgetItem = qobject_cast<WidgetItem *>(itemEngine->rootObject());
    if (!widgetItem && itemEngine->component() && !itemEngine->component()->isError()) {
        // 转换错误，qml的根项不是WidgetItem.
        qWarning() << "Error: The root item must be WidgetItem.";
        widget->setUiError("Error: The root item must be WidgetItem.");
        delete itemEngine;
        return nullptr;
    }

    if (!widgetItem || !itemEngine->component() || itemEngine->component()->isError()) {
        // TODO: 完整错误信息
        widget->setUiError("Error: Component error.");

        delete itemEngine;
        return nullptr;
    }

    WidgetItemPrivate::s_widgetItems.insert(widget, widgetItem);

    itemEngine->setParent(widgetItem);
    itemEngine->initContextProperty();

    QObject::connect(widget, &Widget::widgetDeleted, widget, [] (UkuiPanel::Widget *widget) {
        delete WidgetItemPrivate::s_widgetItems.take(widget);
    });

    widgetItem->setProperty("widget", QVariant::fromValue(widget));
    widget->setProperty("widgetItem", QVariant::fromValue(widgetItem));

    return widgetItem;
}

WidgetItem::WidgetItem(QQuickItem *parent) : QQuickItem(parent)
{

}
