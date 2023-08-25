

#ifndef UKUI_PANEL_WIDGET_ITEM_CONTEXT_H
#define UKUI_PANEL_WIDGET_ITEM_CONTEXT_H

#include <QQmlContext>

namespace UkuiPanel {

class Widget;
class WidgetItemEngine;

class WidgetItemContext : public QQmlContext
{
    Q_OBJECT
    friend class WidgetItemEngine;
public:
    explicit WidgetItemContext(QQmlEngine *engine, WidgetItemEngine *parent);

private:
    void registerProperty(Widget *widget);
    void loadContextData(Widget *widget);
};

} // UkuiPanel

#endif //UKUI_PANEL_WIDGET_ITEM_CONTEXT_H
