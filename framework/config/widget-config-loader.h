

#ifndef UKUI_PANEL_WIDGET_CONFIG_LOADER_H
#define UKUI_PANEL_WIDGET_CONFIG_LOADER_H

#include <QObject>
#include "widget-config.h"

namespace UkuiPanel {

class ConfigLoaderPrivate;

class ConfigLoader
{
public:
    static QString configFileName(const QString &widgetId);
    static WidgetConfig *loadWidgetConfig(const QString &widgetId, const QString &containerId = QString(), const QString &appid = QString());
    static IniConfig *loadConfig(const QString &containerId = QString(), const QString &appid = QString());


    explicit ConfigLoader(const QString &appid, const QString &containerId);
    WidgetConfig *getConfig(const QString &widgetId);
    QString getConfigFileName(const QString &widgetId);

private:
    ConfigLoaderPrivate *d {nullptr};
};

} // UkuiPanel

#endif //UKUI_PANEL_WIDGET_CONFIG_LOADER_H
