

#include "widget.h"
#include "widget-container.h"
#include "config-loader.h"

#include <QDebug>

using namespace UkuiPanel;

namespace UkuiPanel {

class WidgetPrivate
{
public:
    explicit WidgetPrivate(const WidgetMetadata& m);

    QString icon;
    QString name;
    QString tooltip;
    QString version;

    QString uiError;

    WidgetContent content;
    WidgetMetadata metaData;

    WidgetContainer *container {nullptr};
};

WidgetPrivate::WidgetPrivate(const WidgetMetadata &m)
: metaData(m), content(m),
  icon(m.icon()),
  name(m.name()),
  tooltip(m.tooltip()),
  version(m.version())
{

}

}

/**
 * 1.从目录加载完整的metadata信息。
 * 2.实例化widget,初始化组件信息。
 * 3.初始化数据组件，图形组件
 * 4.
 * @param metaData
 * @param parent
 */
Widget::Widget(const WidgetMetadata& metaData, QObject *parent) : QObject(parent), d(new WidgetPrivate(metaData))
{
//    qDebug() << "load widget, id:" << metaData.id() << "name:" << metaData.name()
//             << "authors:" << metaData.authors() << "description:" << metaData.description();
    qRegisterMetaType<Widget *>("Widget*");
    qRegisterMetaType<WidgetConfig *>("WidgetConfig*");
}


Widget::~Widget()
{
    if (d) {
        delete d;
        d = nullptr;
    }
}

QString Widget::id() const
{
    return d->metaData.id();
}

QString Widget::icon() const
{
    return d->icon;
}

void Widget::setIcon(const QString &icon)
{
    d->icon = icon;
    Q_EMIT iconChanged();
}

QString Widget::name() const
{
    return d->name;
}

void Widget::setName(const QString &name)
{
    d->name = name;
    Q_EMIT nameChanged();
}

QString Widget::tooltip() const
{
    return d->tooltip;
}

void Widget::setTooltip(const QString &tooltip)
{
    d->tooltip = tooltip;
    Q_EMIT tooltipChanged();
}

QString Widget::version() const
{
    return d->version;
}

void Widget::setVersion(const QString &version)
{
    d->version = version;
    Q_EMIT versionChanged();
}

QString Widget::website() const
{
    return d->metaData.website();
}

QString Widget::bugReport() const
{
    return d->metaData.bugReport();
}

QString Widget::description() const
{
    return d->metaData.description();
}

QVariantList Widget::authors() const
{
    return d->metaData.authors();;
}

const WidgetMetadata &Widget::metadata() const
{
    return d->metaData;
}

const WidgetContent &Widget::content() const
{
    return d->content;
}

void Widget::setUiError(const QString &error)
{
    d->uiError = error;
}

bool Widget::hasUiError() const
{
    return !d->uiError.isEmpty();
}

QString Widget::uiError() const
{
    return d->uiError;
}

// TODO: init config
WidgetConfig *Widget::config() const
{
    if (!d->container) {
        return nullptr;
    }

    QVariantMap m = d->metaData.config();
    if (m.isEmpty()) {
        return nullptr;
    }

    if (m.value("GlobalOnly").toBool()) {
        return globalConfig();
    }

    return ConfigLoader::getWidgetConfig(d->metaData.id(), d->container->containerId(), d->container->appid());
}

WidgetConfig *Widget::globalConfig() const
{
    return ConfigLoader::getGlobalWidgetConfig(d->metaData.id());
}

void Widget::setContainer(WidgetContainer *container)
{
    WidgetContainer *old = d->container;
    d->container = container;

    if (old) {
        old->disconnect(this, nullptr);
    }

    if (d->container) {
        connect(d->container, &WidgetContainer::orientationChanged, this, &Widget::orientationChanged);
        Q_EMIT orientationChanged();
    }

    Q_EMIT containerChanged(old ? old->containerId() : "", d->container ? d->container->containerId() : "");
}

ContainerProperty::Orientation Widget::orientation() const
{
    if (d->container) {
        return d->container->orientation();
    }

    return ContainerProperty::Horizontal;
}

WidgetContainer *Widget::container() const
{
    return d->container;
}
