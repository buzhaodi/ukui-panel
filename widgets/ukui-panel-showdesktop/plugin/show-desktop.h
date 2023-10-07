

#ifndef UKUI_PANEL_SHOW_DESKTOP_H
#define UKUI_PANEL_SHOW_DESKTOP_H

#include <QObject>

namespace UkuiPanel {

class ShowDesktop : public QObject
{
    Q_OBJECT
public:
    explicit ShowDesktop(QObject *parent = nullptr);

    Q_INVOKABLE void showDesktop();
};

} // UkuiPanel

#endif //UKUI_PANEL_SHOW_DESKTOP_H
