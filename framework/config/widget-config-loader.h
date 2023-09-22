

#ifndef UKUI_PANEL_WIDGET_CONFIG_LOADER_H
#define UKUI_PANEL_WIDGET_CONFIG_LOADER_H

#include <QObject>
#include "widget-config.h"

namespace UkuiPanel {

class WidgetConfigLoaderPrivate;

class WidgetConfigLoader
{
public:
    static QString configFileName(const QString &widgetId);
    static WidgetConfig *loadConfig(const QString &widgetId, const QString &containerId = QString(), const QString &appid = QString());

    explicit WidgetConfigLoader(const QString &appid, const QString &containerId);
    WidgetConfig *getConfig(const QString &widgetId);
    QString getConfigFileName(const QString &widgetId);

private:
    WidgetConfigLoaderPrivate *d {nullptr};
};

} // UkuiPanel

#endif //UKUI_PANEL_WIDGET_CONFIG_LOADER_H
