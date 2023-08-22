

#ifndef UKUI_PANEL_PANEL_H
#define UKUI_PANEL_PANEL_H

#include <QQuickView>

namespace UkuiPanel {

class Panel : public QQuickView
{
    Q_OBJECT
public:
    explicit Panel(QWindow *parent = nullptr);

};

} // UkuiPanel

#endif //UKUI_PANEL_PANEL_H
