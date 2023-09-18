

#ifndef UKUI_PANEL_WIDGET_ITEM_ENGINE_H
#define UKUI_PANEL_WIDGET_ITEM_ENGINE_H

#include <QObject>
#include <QQmlEngine>
#include <QQmlComponent>

namespace UkuiPanel {

class Widget;
class WidgetItemContext;
class WidgetItemEnginePrivate;

/**
 * 共用engine
 */
class WidgetItemEngine : public QObject
{
    Q_OBJECT
    friend class WidgetItemEnginePrivate;
public:
    explicit WidgetItemEngine(Widget *widget, QObject *parent = nullptr);
    ~WidgetItemEngine() override;

    const Widget *widget() const;
    const QQmlEngine *engine() const;
    WidgetItemContext *rootContext() const;

    QObject *rootObject();
    void setSource(const QUrl &url);
    const QQmlComponent *component() const;
    void initContextProperty();

Q_SIGNALS:
    void componentStatusChanged(QQmlComponent::Status status);
    void completed();

public Q_SLOTS:
    void completeInit();

private:
    WidgetItemEnginePrivate *d {nullptr};
};

} // UkuiPanel

#endif //UKUI_PANEL_WIDGET_ITEM_ENGINE_H
