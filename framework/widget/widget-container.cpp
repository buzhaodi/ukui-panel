#include "widget-container.h"
#include "widget.h"
#include <QMap>

namespace UkuiPanel {

class WidgetContainerPrivate
{
public:
    WidgetContainerPrivate() = default;

    // prop
    QString appid;
    QString containerId;
    bool visible {false};
    int radius {0};
    QRect geometry;
    QScreen *screen {nullptr};
    UkuiQuick::Margin *margin {nullptr};
    UkuiQuick::Margin *padding {nullptr};
    UkuiQuick::Position::Pos position {UkuiQuick::Position::NoPosition};

    ContainerProperty::Orientation orientation {ContainerProperty::Horizontal};

    // widgets
    QVector<Widget *> widgets;
};

WidgetContainer::WidgetContainer(const QString &appid, const QString &containerId, QObject *parent) : QObject(parent), d(new WidgetContainerPrivate)
{
    d->appid = appid;
    d->containerId = containerId;
    d->margin = new UkuiQuick::Margin(this);
    d->padding = new UkuiQuick::Margin(this);
    qRegisterMetaType<ContainerProperty::Orientation>("ContainerProperty::Orientation");
    qRegisterMetaType<WidgetContainer*>("WidgetContainer*");
}

QString WidgetContainer::appid() const
{
    return d->appid;
}

QString WidgetContainer::containerId() const
{
    return d->containerId;
}

void WidgetContainer::addWidget(int index, Widget *widget)
{
    if (!widget) {
        return;
    }

    int idx;
    int maxIdx = d->widgets.size();

    if (index < 0 || index > maxIdx) {
        idx = maxIdx;
    } else {
        idx = index;
    }

    d->widgets.insert(idx, widget);
    widget->setContainer(this);
    Q_EMIT widgetAdded(widget);
}

void WidgetContainer::addWidget(Widget *widget)
{
    addWidget(-1, widget);
}

void WidgetContainer::removeWidget(Widget *widget)
{
    if (!widget) {
        return;
    }

    int idx = -1;
    for (int i = 0; i < d->widgets.size(); ++i) {
        if (d->widgets.at(i) == widget) {
            idx = i;
            break;
        }
    }

    if (idx > 0) {
        removeWidget(idx);
    }
}

void WidgetContainer::removeWidget(int index)
{
    if (index < 0 || index > (d->widgets.size() - 1)) {
        return;
    }

    Widget *widget = d->widgets.takeAt(index);
    widget->setContainer(nullptr);
    Q_EMIT widgetRemoved(widget);
}

ContainerProperty::Orientation WidgetContainer::orientation() const
{
    return d->orientation;
}

void WidgetContainer::setOrientation(ContainerProperty::Orientation o)
{
    if (d->orientation == o) {
        return;
    }

    d->orientation = o;
    Q_EMIT orientationChanged();
}

bool WidgetContainer::visible() const
{
    return false;
}

void WidgetContainer::setVisible(bool visible)
{
    if (d->visible == visible) {
        return;
    }

    d->visible = visible;
}

QRect WidgetContainer::geometry() const
{
    return d->geometry;
}

void WidgetContainer::setGeometry(QRect geometry)
{
    if (d->geometry == geometry) {
        return;
    }

    d->geometry = geometry;
    Q_EMIT geometryChanged();
}

UkuiQuick::Margin* WidgetContainer::margin() const
{
    return d->margin;
}

UkuiQuick::Margin *WidgetContainer::padding() const
{
    return d->padding;
}

QScreen *WidgetContainer::screen() const
{
    return d->screen;
}

void WidgetContainer::setScreen(QScreen *screen)
{
    if(d->screen == screen) {
        return;
    }
    d->screen = screen;
    Q_EMIT screenChanged();
}

int WidgetContainer::radius() const
{
    return d->radius;
}

void WidgetContainer::setRadius(int radius)
{
    if (d->radius == radius) {
        return;
    }

    d->radius = radius;
    Q_EMIT radiusChanged();
}

UkuiQuick::Position::Pos WidgetContainer::position() const
{
    return d->position;
}

void WidgetContainer::setPosition(UkuiQuick::Position::Pos position)
{
    if (d->position == position) {
        return;
    }

    d->position = position;
    Q_EMIT positionChanged();
}

} // UkuiPanel
