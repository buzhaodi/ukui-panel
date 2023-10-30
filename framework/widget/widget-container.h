#ifndef UKUI_PANEL_WIDGET_CONTAINER_H
#define UKUI_PANEL_WIDGET_CONTAINER_H

#include <QObject>
#include <QString>
#include <QRect>
#include <QMargins>
#include <QScreen>

#include "widget-property.h"

namespace UkuiPanel {

class Widget;
class WidgetContainerPrivate;

class WidgetContainer : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString appid READ appid CONSTANT FINAL)
    Q_PROPERTY(QString containerId READ containerId CONSTANT FINAL)
    Q_PROPERTY(bool visible READ visible NOTIFY visibleChanged FINAL)
    Q_PROPERTY(QRect geometry READ geometry NOTIFY geometryChanged FINAL)
    Q_PROPERTY(QMargins margins READ margins NOTIFY marginsChanged FINAL)
    Q_PROPERTY(ContainerProperty::Orientation orientation READ orientation NOTIFY orientationChanged FINAL)
    Q_PROPERTY(QScreen* screen READ screen NOTIFY screenChanged FINAL)
public:
    explicit WidgetContainer(const QString &appid, const QString &containerId, QObject *parent = nullptr);

    // prop
    QString appid() const;
    QString containerId() const;

    bool visible() const;
    void setVisible(bool visible);

    QRect geometry() const;
    void setGeometry(QRect geometry);

    QMargins margins() const;
    void setMargins(QMargins margins);

    ContainerProperty::Orientation orientation() const;
    void setOrientation(ContainerProperty::Orientation o);

    // widgets
    void addWidget(Widget *widget);
    void addWidget(int index, Widget *widget);

    void removeWidget(int index);
    void removeWidget(Widget *widget);

    QScreen* screen() const;
    void setScreen(QScreen *screen);

Q_SIGNALS:
    void widgetAdded(UkuiPanel::Widget *widget);
    void widgetRemoved(UkuiPanel::Widget *widget);
    void visibleChanged();
    void geometryChanged();
    void marginsChanged();
    void orientationChanged();
    void screenChanged();

private:
    WidgetContainerPrivate *d {nullptr};
};

} // UkuiPanel

#endif //UKUI_PANEL_WIDGET_CONTAINER_H
