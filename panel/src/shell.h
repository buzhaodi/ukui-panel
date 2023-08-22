
#ifndef UKUI_PANEL_SHELL_H
#define UKUI_PANEL_SHELL_H

#include <QObject>
#include <QMap>

class QScreen;

namespace UkuiPanel {

class Panel;

class Shell : public QObject
{
    Q_OBJECT
public:
    explicit Shell(QObject *parent=nullptr);
    void start();

private:
    QMap<QScreen*, Panel*> m_panels;
};

} // UkuiPanel

#endif //UKUI_PANEL_SHELL_H
