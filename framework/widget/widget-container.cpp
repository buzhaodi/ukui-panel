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
    QRect geometry;
    QMargins margins {0, 0, 0, 0};

    ContainerProperty::Orientation orientation {ContainerProperty::Horizontal};

    // widgets
    QVector<Widget *> widgets;
    QScreen *screen;
};

WidgetContainer::WidgetContainer(const QString &appid, const QString &containerId, QObject *parent) : QObject(parent), d(new WidgetContainerPrivate)
{
    d->appid = appid;
    d->containerId = containerId;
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

QMargins WidgetContainer::margins() const
{
    return d->margins;
}

void WidgetContainer::setMargins(QMargins margins)
{
    if (d->margins == margins) {
        return;
    }

    d->margins = margins;
    Q_EMIT marginsChanged();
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

} // UkuiPanel
