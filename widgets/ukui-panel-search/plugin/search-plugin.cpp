#include "search-plugin.h"
#include "search-button.h"

#include "qqml.h"

void StartMenuPlugin::registerTypes(const char *uri)
{
    Q_ASSERT(QLatin1String(uri) == QLatin1String("org.ukui.panel.search"));
    qmlRegisterType<SearchButton>(uri, 1, 0, "SearchButton");
}
