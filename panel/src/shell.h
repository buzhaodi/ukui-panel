
#ifndef UKUI_PANEL_SHELL_H
#define UKUI_PANEL_SHELL_H

#include <QObject>
#include <QMap>
#include <QtRemoteObjects/qremoteobjectnode.h>
#include <remote-config.h>
#include <ini-config.h>
#include "screens-manager.h"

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
    void initRemoteConfig();

private:
    QMap<Screen*, Panel*> m_panels;
    RemoteConfig *m_remoteConfig = nullptr;
    QRemoteObjectHost m_qroHost;
    ScreensManager *m_screenManager = nullptr;
};

} // UkuiPanel

#endif //UKUI_PANEL_SHELL_H
