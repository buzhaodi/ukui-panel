
#ifndef UKUI_PANEL_WIDGET_CONTAINER_ITEM_H
#define UKUI_PANEL_WIDGET_CONTAINER_ITEM_H

#include <QObject>
#include <QQuickItem>

namespace UkuiPanel {

class Widget;
class WidgetItem;
class WidgetContainer;
class WidgetContainerItemPrivate;

class WidgetContainerItem : public QQuickItem
{
    Q_OBJECT
public:
    static void registerTypes();
    static WidgetContainerItem *loadContainerItem(const QUrl &url, WidgetContainer *container);

    explicit WidgetContainerItem(QQuickItem *parent = nullptr);

    WidgetContainer *container() const;
    Q_INVOKABLE UkuiPanel::WidgetItem *widgetItemForWidget(UkuiPanel::Widget *widget) const;

Q_SIGNALS:
    void widgetAdded(Widget *widget);
    void widgetRemoved(Widget *widget);

protected:
    void classBegin() override;

private:
    void setContainer(WidgetContainer *container);

private:
    WidgetContainerItemPrivate *d {nullptr};
};

class WidgetContainerItemAttached : public QObject
{
    Q_OBJECT
public:
    // Attached prop for WidgetContainer
    static WidgetContainer *qmlAttachedProperties(QObject *object);
};

} // UkuiPanel

QML_DECLARE_TYPEINFO(UkuiPanel::WidgetContainerItemAttached, QML_HAS_ATTACHED_PROPERTIES)

#endif //UKUI_PANEL_WIDGET_CONTAINER_ITEM_H
