
#ifndef UKUI_PANEL_WIDGET_H
#define UKUI_PANEL_WIDGET_H

#include <QObject>
#include "widget-metadata.h"
#include "widget-content.h"
#include "widget-property.h"

namespace UkuiPanel {

class WidgetConfig;
class WidgetPrivate;
class WidgetContainer;

/**
 * 一个"Widget"。
 * widget包含元数据和内容(Content)数据，存放插件的基础数据属性。
 * widget通过元数据进行初始化，被加载到某个容器后，容器赋予其更多新属性。
 */
class Widget : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString id READ id CONSTANT FINAL)
    Q_PROPERTY(QString icon READ icon WRITE setIcon NOTIFY iconChanged)
    Q_PROPERTY(QString name READ name WRITE setName NOTIFY nameChanged)
    Q_PROPERTY(QString tooltip READ tooltip WRITE setTooltip NOTIFY tooltipChanged)
    Q_PROPERTY(QString version READ version WRITE setVersion NOTIFY versionChanged)
    Q_PROPERTY(QString website READ website CONSTANT FINAL)
    Q_PROPERTY(QString bugReport READ bugReport CONSTANT FINAL)
    Q_PROPERTY(QString description READ description CONSTANT FINAL)
    Q_PROPERTY(QVariantList authors READ authors CONSTANT FINAL)
    Q_PROPERTY(WidgetConfig *config READ config CONSTANT FINAL)
    Q_PROPERTY(WidgetConfig *globalConfig READ globalConfig CONSTANT FINAL)
    Q_PROPERTY(ContainerProperty::Orientation orientation READ orientation NOTIFY orientationChanged FINAL)
    Q_PROPERTY(WidgetContainer * container READ container NOTIFY containerChanged)
public:
    explicit Widget(const WidgetMetadata& metaData, QObject *parent=nullptr);
    ~Widget() override;

    QString id() const;

    QString icon() const;
    void setIcon(const QString &icon);

    QString name() const;
    void setName(const QString &name);

    QString tooltip() const;
    void setTooltip(const QString &tooltip);

    QString version() const;
    void setVersion(const QString &version);

    ContainerProperty::Orientation orientation() const;

    QString website() const;
    QString bugReport() const;
    QString description() const;
    QVariantList authors() const;

    const WidgetMetadata &metadata() const;
    const WidgetContent &content() const;

    // 初始化UI组件时，如果出现错误，会存放数据该属性
    void setUiError(const QString &error);
    QString uiError() const;
    bool hasUiError() const;

    WidgetConfig *config() const;
    WidgetConfig *globalConfig() const;

    WidgetContainer *container() const;

private:
    void setContainer(WidgetContainer *container);

Q_SIGNALS:
    void iconChanged();
    void nameChanged();
    void tooltipChanged();
    void versionChanged();
    void orientationChanged();

    // widget生命周期信号
    void widgetDeleted(Widget *widget);
    void containerChanged(const QString &oldId, const QString &newId);

private:
    WidgetPrivate *d {nullptr};
    friend class WidgetContainer;
};

} // UkuiPanel

#endif //UKUI_PANEL_WIDGET_H
