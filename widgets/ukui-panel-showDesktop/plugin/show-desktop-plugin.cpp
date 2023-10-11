

#include "show-desktop-plugin.h"
#include "show-desktop.h"

#include <qqml.h>

void ShowDesktopPlugin::registerTypes(const char *uri)
{
    Q_ASSERT(QLatin1String(uri) == QLatin1String("org.ukui.panel.showDesktop"));
    qmlRegisterType<UkuiPanel::ShowDesktop>(uri, 1, 0, "ShowDesktop");
}
