#ifndef UKUI_PANEL_SHARED_ENGINE_COMPONENT_H
#define UKUI_PANEL_SHARED_ENGINE_COMPONENT_H

#include <QUrl>
#include <QVariant>
#include <QQmlEngine>
#include <QQmlContext>
#include <QQmlComponent>
#include <QObject>

namespace UkuiPanel {

class SharedEngineComponentPrivate;

class SharedEngineComponent : public QObject
{
    Q_OBJECT
public:
    static QQmlEngine *sharedEngine();

    explicit SharedEngineComponent(QQmlContext *rootContext, QObject *parent = nullptr);
    explicit SharedEngineComponent(const QVariantMap &initData, QQmlContext *rootContext, QObject *parent = nullptr);

    ~SharedEngineComponent() override;

    QUrl source() const;
    void setSource(const QUrl &source);

    QObject *rootObject() const;
    QQmlContext *rootContext() const;
    QQmlComponent *component() const;
    QVariantMap initializeData() const;

Q_SIGNALS:
    void componentStatusChanged(QQmlComponent::Status status);

private Q_SLOTS:
    void completedCreateRootObject();

private:
    SharedEngineComponentPrivate *d {nullptr};

    friend class SharedEngineComponentPrivate;
};

} // UkuiPanel

#endif //UKUI_PANEL_SHARED_ENGINE_COMPONENT_H
