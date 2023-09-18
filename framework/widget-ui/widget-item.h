

#ifndef UKUI_PANEL_WIDGET_ITEM_H
#define UKUI_PANEL_WIDGET_ITEM_H

#include <QObject>
#include <QQuickItem>

namespace UkuiPanel {

class Widget;
class WidgetItemPrivate;

/**
 * Widget的图形组件，基于QQuickItem(QML)
 * 包含图形ui全部信息
 * 提供上下文属性widgetItem用于访问Widget实例
 */
class WidgetItem : public QQuickItem
{
    Q_OBJECT
public:
    // 为Widget创建图形组件
    static WidgetItem *itemForWidget(Widget *widget);
    static void registerTypes();

    ~WidgetItem() override;
    Widget *widget() const;

protected:
    void classBegin() override;

public:
    explicit WidgetItem(QQuickItem *parent = nullptr);

private:
    WidgetItemPrivate *d {nullptr};
};

} // UkuiPanel

#endif //UKUI_PANEL_WIDGET_ITEM_H
