

#ifndef UKUI_PANEL_PANEL_H
#define UKUI_PANEL_PANEL_H

#include <QQuickView>
#include <QScreen>
#include <QRect>
#include "shared-engine-view.h"
#include "ini-config.h"
#include "widget-container.h"

namespace UkuiPanel {

class Panel : public SharedEngineView
{
    Q_OBJECT
public:
    enum Position {
        Bottom,
        Left,
        Top,
        Right
    };
    Panel(QScreen *screen, const QString &id, QWindow *parent = nullptr);
    void changeScreen(QScreen *screen);

private Q_SLOTS:
    void onScreenGeometryChanged(const QRect &geometry);
    void setPosition(Panel::Position position);

private:
    QRect refreshRect();
    void initContainer();
    void initWidgets();
    void updateGeometry();

    QScreen *m_screen = nullptr;
    Position m_position = Bottom;
    QString m_id;
    IniConfig *m_config = nullptr;
    WidgetContainer* m_container = nullptr;

};

} // UkuiPanel

#endif //UKUI_PANEL_PANEL_H
