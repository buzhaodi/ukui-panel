

#ifndef UKUI_PANEL_PANEL_H
#define UKUI_PANEL_PANEL_H

#include <QQuickView>
#include <QScreen>
#include <QRect>
#include <widget-container-view.h>
#include <ini-config.h>
#include <widget-container.h>
#include <types.h>
#include "screens-manager.h"
#include "general-config-define.h"

class QAction;

namespace UkuiPanel {

class Panel : public UkuiQuick::WidgetContainerView
{
    Q_OBJECT
public:
    Panel(Screen *screen, const QString &id, QWindow *parent = nullptr);
    void setPanelScreen(Screen *screen);

private Q_SLOTS:
    void onScreenGeometryChanged(const QRect &geometry);
    void setPosition(UkuiQuick::Types::Pos position);
    void setPanelSize(int size);
    void setPanelPolicy(GeneralConfigDefine::PanelSizePolicy sizePolicy);

private:
    void initContainer();
    void loadContainerItem();
    void initWidgets();
    void updateGeometry();
    void refreshRect();

    void loadActions();
    void initSizeAction();
    void updateSizeAction();
    void initPositionAction();
    void updatePositionAction();

private:
    int m_panelSize {48};
    GeneralConfigDefine::PanelSizePolicy m_sizePolicy {GeneralConfigDefine::Small};
    QString m_id;
    UkuiQuick::IniConfig *m_config = nullptr;
    UkuiQuick::WidgetContainer* m_container = nullptr;

    QAction *m_sizeAction {nullptr};
    QAction *m_positionAction {nullptr};
};

} // UkuiPanel

#endif //UKUI_PANEL_PANEL_H
