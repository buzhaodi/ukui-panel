

#include "widget-item-engine.h"
#include "widget-item-context.h"
#include "widget.h"
#include "shared-engine-component.h"

namespace UkuiPanel {

class WidgetItemEnginePrivate
{
public:
    explicit WidgetItemEnginePrivate(WidgetItemEngine *itemEngine);
    ~WidgetItemEnginePrivate() = default;

    WidgetItemEngine *q {nullptr};
    // 每一个widget都有一个自己的上下文
    WidgetItemContext *rootContext {nullptr};
    SharedEngineComponent *component {nullptr};
};

WidgetItemEnginePrivate::WidgetItemEnginePrivate(WidgetItemEngine *itemEngine) : q(itemEngine)
{

}

WidgetItemEngine::WidgetItemEngine(Widget *widget, QObject *parent)
  : QObject(parent),
    d(new WidgetItemEnginePrivate(this))
{
    d->rootContext = new WidgetItemContext(SharedEngineComponent::sharedEngine(), widget, this);
    d->component = new SharedEngineComponent(d->rootContext, this);
}

WidgetItemEngine::~WidgetItemEngine()
{
    if (d) {
        delete d;
        d = nullptr;
    }
}

QObject *WidgetItemEngine::rootObject()
{
    return d->component->rootObject();
}

void WidgetItemEngine::setSource(const QUrl &url)
{
    d->component->setSource(url);
}

const QQmlComponent *WidgetItemEngine::component() const
{
    return d->component->component();
}

const Widget *WidgetItemEngine::widget() const
{
    return d->rootContext->widget();
}

const QQmlEngine *WidgetItemEngine::engine() const
{
    return SharedEngineComponent::sharedEngine();
}

WidgetItemContext *WidgetItemEngine::rootContext() const
{
    return d->rootContext;
}

void WidgetItemEngine::initContextProperty()
{
    if (d->rootContext) {
        d->rootContext->registerProperty();
//        d->rootContext->loadContextData();
    }
}

} // UkuiPanel
