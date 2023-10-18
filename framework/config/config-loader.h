

#ifndef UKUI_PANEL_CONFIG_LOADER_H
#define UKUI_PANEL_CONFIG_LOADER_H

#include <QObject>
#include "widget-config.h"

namespace UkuiPanel {

class ConfigLoaderPrivate;

/**
 * 1.绝对全局: ~/.config/org.ukui/widget-config-global/xxx.conf
 * 2.应用全局: ~/.config/appid/config-global/xxx.conf
 * 3.非全局config: ~/.config/appid/containerId/xxx.conf
 *
 * widget配置分为：绝对全局，非全局
 * container配置为：应用全局，非全局
 * app配置为：应用全局
 */
class ConfigLoader
{
public:
    static QString configFileName(const QString &widgetId);

    // 绝对全局配置
    static WidgetConfig *getGlobalWidgetConfig(const QString &widgetId);
    static IniConfig *getGlobalConfig(const QString &id);

    // 应用全局
    static WidgetConfig *getGlobalWidgetConfig(const QString &widgetId, const QString &appid);
    static IniConfig *getGlobalConfig(const QString &id, const QString &appid);

    // 非全局
    static WidgetConfig *getWidgetConfig(const QString &widgetId, const QString &containerId, const QString &appid);
    static IniConfig *getConfig(const QString &id, const QString &containerId, const QString &appid);

    // 应用配置: ~/.config/appid/{id}.conf
    static IniConfig *getConfig(const QString &id, const QString &appid);

    explicit ConfigLoader(const QString &appid, const QString &containerId);
    WidgetConfig *getConfig(const QString &widgetId);
    QString getConfigFileName(const QString &widgetId);

private:
    static WidgetConfig *loadConfig(const QString &id, const QString &subName, const QString &topName);

private:
    ConfigLoaderPrivate *d {nullptr};
};

} // UkuiPanel

#endif //UKUI_PANEL_CONFIG_LOADER_H
