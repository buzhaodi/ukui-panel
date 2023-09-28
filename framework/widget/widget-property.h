#ifndef UKUI_PANEL_WIDGET_PROPERTY_H
#define UKUI_PANEL_WIDGET_PROPERTY_H

#include <QObject>

namespace UkuiPanel {

class ContainerProperty
{
    Q_GADGET
public:
    enum Orientation {
        Vertical,
        Horizontal
    };
    Q_ENUM(Orientation)
};

}

Q_DECLARE_METATYPE(UkuiPanel::ContainerProperty::Orientation)

#endif //UKUI_PANEL_WIDGET_PROPERTY_H
