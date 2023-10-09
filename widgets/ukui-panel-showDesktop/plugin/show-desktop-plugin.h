
#ifndef UKUI_PANEL_SHOW_DESKTOP_PLUGIN_H
#define UKUI_PANEL_SHOW_DESKTOP_PLUGIN_H

#include <QQmlExtensionPlugin>

class ShowDesktopPlugin : public QQmlExtensionPlugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID QQmlExtensionInterface_iid)
public:
    void registerTypes(const char *uri) override;
};

#endif //UKUI_PANEL_SHOW_DESKTOP_PLUGIN_H
