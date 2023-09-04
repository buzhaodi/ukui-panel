
#include "widget-item-context.h"
#include "widget-item-engine.h"
#include "widget.h"

namespace UkuiPanel {

WidgetItemContext::WidgetItemContext(QQmlEngine *engine, Widget *widget, WidgetItemEngine *parent)
  : QQmlContext(engine, parent), m_widget(widget)
{
    // init context property
    setContextProperty("widget", m_widget);
}

void WidgetItemContext::loadContextData()
{
    // TODO: data接口
}

void WidgetItemContext::registerProperty()
{
    //
}

Widget *WidgetItemContext::widget() const
{
    return m_widget;
}

} // UkuiPanel
