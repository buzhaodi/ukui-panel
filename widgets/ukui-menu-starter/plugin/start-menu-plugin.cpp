#include "start-menu-plugin.h"
#include "start-menu-button.h"

#include "qqml.h"

void StartMenuPlugin::registerTypes(const char *uri)
{
    Q_ASSERT(QLatin1String(uri) == QLatin1String("org.ukui.menu.starter"));
    qmlRegisterType<StartMenuButton>(uri, 1, 0, "StartMenuButton");
}
