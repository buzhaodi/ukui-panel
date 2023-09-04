
#ifndef UKUI_PANEL_WIDGET_ITEM_ATTACHED_H
#define UKUI_PANEL_WIDGET_ITEM_ATTACHED_H

#include <QObject>
#include <qqml.h>

namespace UkuiPanel {

class Widget;

class WidgetItemAttached : public QObject
{
    Q_OBJECT
//    QML_ATTACHED(WidgetItemAttached)
public:
    static Widget *qmlAttachedProperties(QObject *object);

    explicit WidgetItemAttached(QObject *parent=nullptr);
};

} // UkuiPanel

// 添加附加属性
QML_DECLARE_TYPEINFO(UkuiPanel::WidgetItemAttached, QML_HAS_ATTACHED_PROPERTIES)

#endif //UKUI_PANEL_WIDGET_ITEM_ATTACHED_H
