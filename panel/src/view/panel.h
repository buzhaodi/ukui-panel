

#ifndef UKUI_PANEL_PANEL_H
#define UKUI_PANEL_PANEL_H

#include <QQuickView>
#include <QScreen>
#include <QRect>
#include <shared-engine-view.h>
#include <ini-config.h>
#include <widget-container.h>
#include <types.h>
#include "screens-manager.h"

namespace UkuiPanel {

class Panel : public UkuiQuick::SharedEngineView
{
    Q_OBJECT
public:
    Panel(Screen *screen, const QString &id, QWindow *parent = nullptr);
    void setPanelScreen(Screen *screen);

private Q_SLOTS:
    void onScreenGeometryChanged(const QRect &geometry);
    void setPosition(UkuiQuick::Types::Pos position);
    void setPanelSize(int size);

private:
    void initContainer();
    void loadContainerItem();
    void initWidgets();
    void updateGeometry();
    void refreshRect();

private:
    int m_panelSize {48};
    QString m_id;
    UkuiQuick::IniConfig *m_config = nullptr;
    UkuiQuick::WidgetContainer* m_container = nullptr;
};

} // UkuiPanel

#endif //UKUI_PANEL_PANEL_H
