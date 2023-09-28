#include "widget-container-item.h"
#include "widget.h"
#include "widget-ui/widget-item.h"
#include "widget-container.h"
#include "shared-engine-component.h"

#include <mutex>

std::once_flag containerOnceFlag;

namespace UkuiPanel {

// TODO: 整合container和widget
class WidgetContainerItemPrivate
{
public:
    WidgetContainer *container {nullptr};
};

// ====== WidgetContainerItem ====== //
void WidgetContainerItem::registerTypes()
{
    WidgetItem::registerTypes();
    const char *uri = "org.ukui.panel.container";
    qmlRegisterType<WidgetContainerItem>(uri, 1, 0, "WidgetContainerItem");
    qmlRegisterUncreatableType<WidgetContainerItemAttached>(uri, 1, 0, "WidgetContainer", "For WidgetContainer attached prop.");
}

WidgetContainerItem *WidgetContainerItem::loadContainerItem(const QUrl &url, WidgetContainer *container)
{
    if (url.isEmpty()) {
        return nullptr;
    }

    std::call_once(containerOnceFlag, [] {
        WidgetContainerItem::registerTypes();
    });

    auto context = new QQmlContext(SharedEngineComponent::sharedEngine()->rootContext());
    auto component = new SharedEngineComponent(context);

    context->setContextProperty("container", container);
    component->setSource(url);

    auto item = qobject_cast<WidgetContainerItem *>(component->rootObject());
    if (!item && component->component() && !component->component()->isError()) {
        qWarning() << "Error: The root item must be WidgetContainerItem.";
        delete context;
        delete component;
        return nullptr;
    }

    if (!item || !component->component() || component->component()->isError()) {
        delete context;
        delete component;
        return nullptr;
    }

    context->setParent(item);
    component->setParent(item);

    return item;
}

WidgetContainerItem::WidgetContainerItem(QQuickItem *parent) : d(new WidgetContainerItemPrivate)
{

}

WidgetItem *WidgetContainerItem::widgetItemForWidget(Widget *widget) const
{
    if (!widget) {
        return nullptr;
    }

    return WidgetItem::itemForWidget(widget);
}

WidgetContainer *WidgetContainerItem::container() const
{
    return d->container;
}

void WidgetContainerItem::classBegin()
{
    QQuickItem::classBegin();

    QQmlContext *context = QQmlEngine::contextForObject(this)->parentContext();
    if (context) {
        if (auto c = context->contextProperty("container").value<WidgetContainer*>()) {
            setContainer(c);
        }
    }
}

void WidgetContainerItem::setContainer(WidgetContainer *container)
{
    d->container = container;
    if (container) {
        connect(container, &WidgetContainer::widgetAdded, this, &WidgetContainerItem::widgetAdded);
        connect(container, &WidgetContainer::widgetRemoved, this, &WidgetContainerItem::widgetRemoved);
    }
}

// ====== WidgetContainerItemAttached ====== //
WidgetContainer *WidgetContainerItemAttached::qmlAttachedProperties(QObject *object)
{
    auto containerItem = qobject_cast<WidgetContainerItem *>(object);
    if (containerItem) {
        return containerItem->container();
    }

    return nullptr;
}

} // UkuiPanel
