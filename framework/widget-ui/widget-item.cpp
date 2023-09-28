
#include "widget-item.h"
#include "widget-item-engine.h"
#include "widget-item-context.h"
#include "widget-item-attached.h"

#include "widget.h"

#include <QHash>
#include <qqml.h>

#include <mutex>

std::once_flag flag;

using namespace UkuiPanel;

namespace UkuiPanel {

class WidgetItemPrivate
{
public:
    Widget *widget {nullptr};
    static QHash<Widget*, WidgetItem*> s_widgetItems;
};

QHash<Widget*, WidgetItem*> WidgetItemPrivate::s_widgetItems = QHash<Widget*, WidgetItem*>();

}

// 注册类型信息
void WidgetItem::registerTypes()
{
    const char *uri = "org.ukui.panel.widgets";
    qmlRegisterType<WidgetItem>(uri, 1, 0, "WidgetItem");
    // Attached Prop.
    qmlRegisterUncreatableType<WidgetItemAttached>(uri, 1, 0, "Widget", "For widgetItem attached prop.");
    // enum
    qmlRegisterUncreatableType<ContainerProperty>(uri, 1, 0, "ContainerProperty", "For ContainerProperty.");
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
        widget->setUiError(itemEngine->component()->errorString());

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

WidgetItem::WidgetItem(QQuickItem *parent) : QQuickItem(parent), d(new WidgetItemPrivate)
{
    //
}

WidgetItem::~WidgetItem()
{
    if (d) {
        delete d;
        d = nullptr;
    }
}

void WidgetItem::classBegin()
{
    QQuickItem::classBegin();

    // context
    auto context = qobject_cast<WidgetItemContext *>(QQmlEngine::contextForObject(this)->parentContext());
    if (context) {
        d->widget = context->widget();
    }
}

Widget *WidgetItem::widget() const
{
    return d->widget;
}
