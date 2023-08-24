//
// Created by hxf on 23-8-23.
//

#include "widget-loader.h"
#include "widget-metadata.h"
#include "widget.h"

#include <QDir>
#include <QMap>
#include <QHash>
#include <QPointer>
#include <QDebug>

using namespace UkuiPanel;

namespace UkuiPanel {

class WidgetLoaderPrivate
{
public:
    explicit WidgetLoaderPrivate() {
        widgetSearchPath << ":/ukui-panel/widgets" << "/usr/share/ukui-panel/widgets" << (QDir::homePath() + "/.local/share/ukui-panel/widgets");
    }

    WidgetMetadata findMetadata(const QString &id) const {
        return m_metadataCache.value(id);
    }

    void cacheMetadata(const WidgetMetadata& metaData) {
        m_metadataCache.insert(metaData.id(), metaData);
//        if (!m_metadataCache.contains(metaData.id())) {
//            m_metadataCache.insert(metaData.id(), metaData);
//        }
    }

public:
    QStringList widgetSearchPath;

private:
    QHash<QString, WidgetMetadata> m_metadataCache;
};

}

WidgetLoader::WidgetLoader(QObject *parent) : QObject(parent), d(new WidgetLoaderPrivate())
{

}

Widget *WidgetLoader::loadWidget(const QString &id)
{
    WidgetMetadata metaData = loadMetaData(id);
    if (!metaData.isValid()) {
        return nullptr;
    }

    Widget *widget = new Widget(metaData);

    return widget;
}

WidgetMetadata WidgetLoader::loadMetaData(const QString &id)
{
    WidgetMetadata metaData = d->findMetadata(id);
    if (metaData.isValid()) {
        return metaData;
    }

    for (const auto &path : d->widgetSearchPath) {
        QDir dir(path);
        if (!dir.exists()) {
            continue;
        }

        QStringList subDirList = dir.entryList(QDir::Dirs);
        if (subDirList.contains(id)) {
            qDebug() << "loadMetaData for:" << id;
            metaData = WidgetMetadata(dir.absoluteFilePath(id));
            if (metaData.isValid()) {
                d->cacheMetadata(metaData);
                return metaData;
            }
            break;
        }
    }

    qWarning() << "can not find widget:" << id;
    return {};
}

WidgetLoader::~WidgetLoader()
{
    if (d) {
        delete d;
        d = nullptr;
    }
}
