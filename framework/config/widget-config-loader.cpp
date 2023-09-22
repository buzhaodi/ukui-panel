

#include "widget-config-loader.h"
#include <QStandardPaths>
#include <QDir>
#include <QMap>
#include <QDebug>
#include <QVariant>
#include <QStringLiteral>

namespace UkuiPanel {

class ConfigLoaderPrivate
{
public:
    ConfigLoaderPrivate() = default;

    QString appid;
    QString containerId;

    // var
    static QMap<QString, QMap<QString, WidgetConfig*>* > globalCache;

    // func
    static bool hasContainer(const QString &container);
    static QString globalAppid();
    static QString globalContainerId();
    static QString constructFileName(const QString &widgetId);
    static QString constructFilePath(const QString &appid, const QString &containerId);
    static QString rootConfigPath();
    static QString configPath();
};

QMap<QString, QMap<QString, WidgetConfig*>* > ConfigLoaderPrivate::globalCache = QMap<QString, QMap<QString, WidgetConfig*>* >();

bool ConfigLoaderPrivate::hasContainer(const QString &container)
{
    return globalCache.contains(container);
}

QString ConfigLoaderPrivate::constructFileName(const QString &widgetId)
{
    return widgetId + QStringLiteral(".conf");
}

QString ConfigLoaderPrivate::rootConfigPath()
{
    return constructFilePath(globalAppid(), globalContainerId());
}

QString ConfigLoaderPrivate::globalAppid()
{
    return QStringLiteral("org.ukui");
}

QString ConfigLoaderPrivate::globalContainerId()
{
    return QStringLiteral("widget-config-global");
}

QString ConfigLoaderPrivate::constructFilePath(const QString &appid, const QString &containerId)
{
    return QString(QDir::homePath() + QStringLiteral("/.config/%1/%2/")).arg(appid, containerId);
}

// ====== ConfigLoader ====== //
ConfigLoader::ConfigLoader(const QString &appid, const QString &containerId) : d(new ConfigLoaderPrivate)
{
    d->appid = appid;
    d->containerId = containerId;
}

WidgetConfig *ConfigLoader::getConfig(const QString &widgetId)
{
    return ConfigLoader::loadWidgetConfig(widgetId, d->containerId, d->appid);
}

WidgetConfig *
ConfigLoader::loadWidgetConfig(const QString &widgetId, const QString &containerId, const QString &appid)
{
    if (widgetId.isEmpty()) {
        return nullptr;
    }

    QString app = appid;
    QString container =  containerId;
    if (appid.isEmpty() || containerId.isEmpty()) {
        app = ConfigLoaderPrivate::globalAppid();
        container = ConfigLoaderPrivate::globalContainerId();
    }

    QString cacheKey = app + "-" + container;
    if (ConfigLoaderPrivate::hasContainer(cacheKey)) {
        const QMap<QString, WidgetConfig*> *map = ConfigLoaderPrivate::globalCache.value(cacheKey);
        if (map->contains(widgetId)) {
            return map->value(widgetId);
        }
    }

    QString configPath = ConfigLoaderPrivate::constructFilePath(app, container);
    if (!QFile::exists(configPath)) {
        QDir().mkpath(configPath);
    }

    // not create.
    QString filename = configPath + ConfigLoaderPrivate::constructFileName(widgetId);
//    QFile f(filename);
//    if (!f.exists()) {
//        f.open(QFile::WriteOnly);
//        f.close();
//    }

    auto widgetConfig = new WidgetConfig(filename);
    if (ConfigLoaderPrivate::hasContainer(cacheKey)) {
        ConfigLoaderPrivate::globalCache.value(cacheKey)->insert(widgetId, widgetConfig);
    } else {
        auto map = new QMap<QString, WidgetConfig*>;
        map->insert(widgetId, widgetConfig);
        ConfigLoaderPrivate::globalCache.insert(cacheKey, map);
    }

    return widgetConfig;
}

QString ConfigLoader::configFileName(const QString &widgetId)
{
    return ConfigLoaderPrivate::constructFileName(widgetId);
}

QString ConfigLoader::getConfigFileName(const QString &widgetId)
{
    return ConfigLoaderPrivate::constructFilePath(d->appid, d->containerId) + ConfigLoader::configFileName(widgetId);
}

IniConfig *ConfigLoader::loadConfig(const QString &containerId, const QString &appid)
{
    return loadWidgetConfig(containerId, containerId, appid);
}

} // UkuiPanel
