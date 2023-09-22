

#include "widget-config-loader.h"
#include <QStandardPaths>
#include <QDir>
#include <QMap>
#include <QDebug>
#include <QVariant>
#include <QStringLiteral>

namespace UkuiPanel {

class WidgetConfigLoaderPrivate
{
public:
    WidgetConfigLoaderPrivate() = default;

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

QMap<QString, QMap<QString, WidgetConfig*>* > WidgetConfigLoaderPrivate::globalCache = QMap<QString, QMap<QString, WidgetConfig*>* >();

bool WidgetConfigLoaderPrivate::hasContainer(const QString &container)
{
    return globalCache.contains(container);
}

QString WidgetConfigLoaderPrivate::constructFileName(const QString &widgetId)
{
    return widgetId + QStringLiteral(".conf");
}

QString WidgetConfigLoaderPrivate::rootConfigPath()
{
    return constructFilePath(globalAppid(), globalContainerId());
}

QString WidgetConfigLoaderPrivate::globalAppid()
{
    return QStringLiteral("org.ukui");
}

QString WidgetConfigLoaderPrivate::globalContainerId()
{
    return QStringLiteral("widget-config-global");
}

QString WidgetConfigLoaderPrivate::constructFilePath(const QString &appid, const QString &containerId)
{
    return QString(QDir::homePath() + QStringLiteral("/.config/%1/%2/")).arg(appid, containerId);
}

// ====== WidgetConfigLoader ====== //
WidgetConfigLoader::WidgetConfigLoader(const QString &appid, const QString &containerId) : d(new WidgetConfigLoaderPrivate)
{
    d->appid = appid;
    d->containerId = containerId;
}

WidgetConfig *WidgetConfigLoader::getConfig(const QString &widgetId)
{
    return WidgetConfigLoader::loadConfig(widgetId, d->containerId, d->appid);
}

WidgetConfig *
WidgetConfigLoader::loadConfig(const QString &widgetId, const QString &containerId, const QString &appid)
{
    if (widgetId.isEmpty()) {
        return nullptr;
    }

    QString app = appid;
    QString container =  containerId;
    if (appid.isEmpty() || containerId.isEmpty()) {
        app = WidgetConfigLoaderPrivate::globalAppid();
        container = WidgetConfigLoaderPrivate::globalContainerId();
    }

    QString cacheKey = app + "-" + container;
    if (WidgetConfigLoaderPrivate::hasContainer(cacheKey)) {
        const QMap<QString, WidgetConfig*> *map = WidgetConfigLoaderPrivate::globalCache.value(cacheKey);
        if (map->contains(widgetId)) {
            return map->value(widgetId);
        }
    }

    QString configPath = WidgetConfigLoaderPrivate::constructFilePath(app, container);
    if (!QFile::exists(configPath)) {
        QDir().mkpath(configPath);
    }

    // not create.
    QString filename = configPath + WidgetConfigLoaderPrivate::constructFileName(widgetId);
//    QFile f(filename);
//    if (!f.exists()) {
//        f.open(QFile::WriteOnly);
//        f.close();
//    }

    auto widgetConfig = new WidgetConfig(filename);
    if (WidgetConfigLoaderPrivate::hasContainer(cacheKey)) {
        WidgetConfigLoaderPrivate::globalCache.value(cacheKey)->insert(widgetId, widgetConfig);
    } else {
        auto map = new QMap<QString, WidgetConfig*>;
        map->insert(widgetId, widgetConfig);
        WidgetConfigLoaderPrivate::globalCache.insert(cacheKey, map);
    }

    return widgetConfig;
}

QString WidgetConfigLoader::configFileName(const QString &widgetId)
{
    return WidgetConfigLoaderPrivate::constructFileName(widgetId);
}

QString WidgetConfigLoader::getConfigFileName(const QString &widgetId)
{
    return WidgetConfigLoaderPrivate::constructFilePath(d->appid, d->containerId) + WidgetConfigLoader::configFileName(widgetId);
}

} // UkuiPanel
