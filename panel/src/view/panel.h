

#ifndef UKUI_PANEL_PANEL_H
#define UKUI_PANEL_PANEL_H

#include <QQuickView>
#include <QScreen>
#include <QRect>
#include <ukui-quick/shared-engine-view.h>
#include <ukui-quick/global.h>
#include "ini-config.h"
#include "widget-container.h"

namespace UkuiPanel {

class Panel : public UkuiQuick::SharedEngineView
{
    Q_OBJECT
public:
    Panel(QScreen *screen, const QString &id, QWindow *parent = nullptr);
    void setPanelScreen(QScreen *screen);

private Q_SLOTS:
    void onScreenGeometryChanged(const QRect &geometry);
    void setPosition(UkuiQuick::Position::Pos position);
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
    IniConfig *m_config = nullptr;
    WidgetContainer* m_container = nullptr;
};

} // UkuiPanel

#endif //UKUI_PANEL_PANEL_H
