
#include "widget-item-context.h"
#include "widget-item-engine.h"
#include "widget.h"

namespace UkuiPanel {

WidgetItemContext::WidgetItemContext(QQmlEngine *engine, WidgetItemEngine *parent) : QQmlContext(engine, parent)
{

}

void WidgetItemContext::loadContextData(Widget *widget)
{
    // TODO: data接口
}

void WidgetItemContext::registerProperty(Widget *widget)
{
    setContextProperty("widget", widget);
}

} // UkuiPanel
