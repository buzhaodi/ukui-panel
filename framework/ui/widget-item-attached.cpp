
#include "widget-item-attached.h"
#include "widget.h"
#include "widget-item.h"
#include "widget-item-context.h"

#include <QQmlEngine>
#include <QQmlContext>

namespace UkuiPanel {

Widget *WidgetItemAttached::qmlAttachedProperties(QObject *object)
{
    auto widgetItem = qobject_cast<WidgetItem *>(object);
    if (widgetItem) {
        return widgetItem->widget();
    }

    QQmlContext *context = QQmlEngine::contextForObject(object);
    while (context) {
        context = context->parentContext();
        if (auto c = qobject_cast<WidgetItemContext *>(context)) {
            return c->widget();
        }
    }

    return nullptr;
}

WidgetItemAttached::WidgetItemAttached(QObject *parent) : QObject(parent)
{

}

} // UkuiPanel
