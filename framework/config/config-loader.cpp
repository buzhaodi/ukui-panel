

#include "config-loader.h"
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
    static QString globalAppContainerId();
    static QString constructFileName(const QString &widgetId);
    static QString constructFilePath(const QString &appid, const QString &containerId);
    static QString rootConfigPath();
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

QString ConfigLoaderPrivate::globalAppContainerId()
{
    return QStringLiteral("config-global");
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
    return ConfigLoader::getWidgetConfig(widgetId, d->containerId, d->appid);
}

QString ConfigLoader::configFileName(const QString &widgetId)
{
    return ConfigLoaderPrivate::constructFileName(widgetId);
}

QString ConfigLoader::getConfigFileName(const QString &widgetId)
{
    return ConfigLoaderPrivate::constructFilePath(d->appid, d->containerId) + ConfigLoader::configFileName(widgetId);
}

// static method
WidgetConfig *ConfigLoader::getGlobalWidgetConfig(const QString &widgetId)
{
    return loadConfig(widgetId, ConfigLoaderPrivate::globalContainerId(), ConfigLoaderPrivate::globalAppid());
}

IniConfig *ConfigLoader::getGlobalConfig(const QString &id)
{
    return getGlobalWidgetConfig(id);
}

WidgetConfig *ConfigLoader::getGlobalWidgetConfig(const QString &widgetId, const QString &appid)
{
    return loadConfig(widgetId, ConfigLoaderPrivate::globalAppContainerId(), appid);
}

IniConfig *ConfigLoader::getGlobalConfig(const QString &id, const QString &appid)
{
    return getGlobalWidgetConfig(id, appid);
}

WidgetConfig *ConfigLoader::getWidgetConfig(const QString &widgetId, const QString &containerId, const QString &appid)
{
    if (containerId.isEmpty()) {
        return nullptr;
    }
    return loadConfig(widgetId, containerId, appid);
}

IniConfig *ConfigLoader::getConfig(const QString &id, const QString &containerId, const QString &appid)
{
    return getWidgetConfig(id, containerId, appid);
}

IniConfig *ConfigLoader::getConfig(const QString &id, const QString &appid)
{
    return loadConfig(id, "", appid);
}

// role: ~/.config/{topName}/{subName}/{id}.conf
WidgetConfig *ConfigLoader::loadConfig(const QString &id, const QString &subName, const QString &topName)
{
    if (id.isEmpty() || topName.isEmpty()) {
        return nullptr;
    }

    QString cacheKey = QString("%1-%2").arg(topName).arg(subName);
    if (ConfigLoaderPrivate::hasContainer(cacheKey)) {
        const QMap<QString, WidgetConfig*> *map = ConfigLoaderPrivate::globalCache.value(cacheKey);
        if (map->contains(id)) {
            return map->value(id);
        }
    }

    QString configPath = ConfigLoaderPrivate::constructFilePath(topName, subName);
    if (!QFile::exists(configPath)) {
        QDir().mkpath(configPath);
    }

    // not create.
    QString filename = configPath + ConfigLoaderPrivate::constructFileName(id);
//    QFile f(filename);
//    if (!f.exists()) {
//        f.open(QFile::WriteOnly);
//        f.close();
//    }

    auto widgetConfig = new WidgetConfig(filename);
    if (ConfigLoaderPrivate::hasContainer(cacheKey)) {
        ConfigLoaderPrivate::globalCache.value(cacheKey)->insert(id, widgetConfig);
    } else {
        auto map = new QMap<QString, WidgetConfig*>;
        map->insert(id, widgetConfig);
        ConfigLoaderPrivate::globalCache.insert(cacheKey, map);
    }

    return widgetConfig;
}

} // UkuiPanel
