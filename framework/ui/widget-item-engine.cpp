

#include "widget-item-engine.h"
#include "widget-item-context.h"
#include "widget.h"

#include <memory>

namespace UkuiPanel {

class WidgetItemEnginePrivate
{
public:
    static std::shared_ptr<QQmlEngine> sharedItemEngine();

    explicit WidgetItemEnginePrivate(WidgetItemEngine *itemEngine);
    ~WidgetItemEnginePrivate() = default;

    void setSource(const QUrl &url);

public:
    Widget *widget {nullptr};
    WidgetItemEngine *q {nullptr};

    QUrl source;
    QObject *rootObject {nullptr};
    // source对应的qml组件
    QQmlComponent *component {nullptr};
    // 每一个widget都有一个自己的上下文
    WidgetItemContext *rootContext {nullptr};

private:
    // 所有组件公共的 engine
    static std::shared_ptr<QQmlEngine> s_sharedEngine;
};

std::shared_ptr<QQmlEngine> WidgetItemEnginePrivate::s_sharedEngine = std::shared_ptr<QQmlEngine>();

std::shared_ptr<QQmlEngine> WidgetItemEnginePrivate::sharedItemEngine()
{
    if (!s_sharedEngine) {
        s_sharedEngine = std::make_shared<QQmlEngine>();
    }
    return s_sharedEngine;
}

WidgetItemEnginePrivate::WidgetItemEnginePrivate(WidgetItemEngine *itemEngine) : q(itemEngine)
{
    sharedItemEngine();
}

// 初始化component,通过source加载qml对象
void WidgetItemEnginePrivate::setSource(const QUrl &url)
{
    if (url.isEmpty()) {
        return;
    }

    source = url;

    delete component;
    component = new QQmlComponent(WidgetItemEnginePrivate::sharedItemEngine().get(), q);
    QObject::connect(component, &QQmlComponent::statusChanged, q, &WidgetItemEngine::componentStatusChanged);

    component->loadUrl(source);
    rootObject = component->beginCreate(rootContext);

    if (component->isReady() || component->isError()) {
        q->completeInit();

    } else {
        QObject::connect(component, &QQmlComponent::statusChanged, q, &WidgetItemEngine::completeInit);
    }
}

WidgetItemEngine::WidgetItemEngine(Widget *widget, QObject *parent) : QObject(parent),
    d(new WidgetItemEnginePrivate(this))
{
    d->widget = widget;
    d->rootContext = new WidgetItemContext(WidgetItemEnginePrivate::sharedItemEngine().get(), this);
}

WidgetItemEngine::~WidgetItemEngine()
{
    if (d) {
        d->rootObject->deleteLater();
        delete d;
        d = nullptr;
    }
}

void WidgetItemEngine::completeInit()
{
    if (!d->component) {
        qWarning() << "Component is not init.";
        return;
    }

    if (!d->component->isReady() || d->component->isError()) {
        // TODO: 完整的错误信息
        qWarning() << "Component: " << d->component->errorString();
        return;
    }

    // TODO: 初始化属性
//    const QVariantMap initProp = widget->metadata().initProp();
//    QVariantMap::const_iterator iterator = initProp.constBegin();
//    for (; iterator != initProp.constEnd() ; ++iterator) {
//        rootObject->setProperty(iterator.key().toUtf8().data(), iterator.value());
//    }

    d->component->completeCreate();
    Q_EMIT completed();
}

QObject *WidgetItemEngine::rootObject()
{
    return d->rootObject;
}

void WidgetItemEngine::setSource(const QUrl &url)
{
    d->setSource(url);
}

const QQmlComponent *WidgetItemEngine::component() const
{
    return d->component;
}

const Widget *WidgetItemEngine::widget() const
{
    return d->widget;
}

const QQmlEngine *WidgetItemEngine::engine() const
{
    return WidgetItemEnginePrivate::sharedItemEngine().get();
}

WidgetItemContext *WidgetItemEngine::rootContext() const
{
    return d->rootContext;
}

void WidgetItemEngine::initContextProperty()
{
    if (d->rootContext) {
        d->rootContext->registerProperty(d->widget);
//        d->rootContext->loadContextData(d->widget);
    }
}

} // UkuiPanel
