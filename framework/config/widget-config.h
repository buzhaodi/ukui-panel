
#ifndef UKUI_PANEL_WIDGET_CONFIG_H
#define UKUI_PANEL_WIDGET_CONFIG_H

#include "ini-config.h"

namespace UkuiPanel {

class WidgetConfigLoader;

class WidgetConfig : public IniConfig
{
    Q_OBJECT
    friend class WidgetConfigLoader;
public:
    WidgetConfig() = delete;

private:
    explicit WidgetConfig(const QString &file, QObject *parent = nullptr);
};

} // UkuiPanel

#endif //UKUI_PANEL_WIDGET_CONFIG_H
