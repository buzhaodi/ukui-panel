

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
    explicit WidgetItemContext(QQmlEngine *engine, Widget *widget, WidgetItemEngine *parent);

    Widget *widget() const;

private:
    void registerProperty();
    void loadContextData();

private:
    Widget *m_widget {nullptr};
};

} // UkuiPanel

#endif //UKUI_PANEL_WIDGET_ITEM_CONTEXT_H
