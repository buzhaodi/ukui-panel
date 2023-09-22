//
// Created by hxf on 23-9-18.
//

#ifndef UKUI_PANEL_WIDGET_CONTAINER_H
#define UKUI_PANEL_WIDGET_CONTAINER_H

#include <QObject>
#include <QString>
#include <QRect>
#include <QMargins>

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
    Q_PROPERTY(WidgetContainer::Orientation orientation READ orientation NOTIFY orientationChanged FINAL)
public:
    enum Orientation {
        LeftToRight,
        TopToBottom
    };
    Q_ENUM(Orientation)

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

    WidgetContainer::Orientation orientation() const;
    void setOrientation(WidgetContainer::Orientation o);

    // widgets
    void addWidget(Widget *widget);
    void addWidget(int index, Widget *widget);

    void removeWidget(int index);
    void removeWidget(Widget *widget);

Q_SIGNALS:
    void widgetAdded(const QString &id);
    void widgetRemoved(const QString &id);
    void visibleChanged();
    void geometryChanged();
    void marginsChanged();
    void orientationChanged();

private:
    WidgetContainerPrivate *d {nullptr};
};

} // UkuiPanel

Q_DECLARE_METATYPE(UkuiPanel::WidgetContainer::Orientation)

#endif //UKUI_PANEL_WIDGET_CONTAINER_H
