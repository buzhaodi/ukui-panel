#include "task-view-plugin.h"
#include "task-view-button.h"

#include "qqml.h"

void StartMenuPlugin::registerTypes(const char *uri)
{
    Q_ASSERT(QLatin1String(uri) == QLatin1String("org.ukui.panel.taskView"));
    qmlRegisterType<TaskViewButton>(uri, 1, 0, "TaskViewButton");
}
