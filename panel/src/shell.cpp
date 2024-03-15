

#include "shell.h"
#include "panel.h"

#include <QScreen>
#include <QGuiApplication>
#include <config-loader.h>

using namespace UkuiPanel;

Shell::Shell(QObject *parent) : QObject(parent)
{
    m_screenManager = new ScreensManager(this);
}

void Shell::start()
{
    Screen *primary = m_screenManager->primaryScreen();
    auto panel = new Panel(primary, "panel0");
    m_panels.insert(primary, panel);
    panel->show();
    for(Screen * screen : m_screenManager->screens()) {
        if(screen != primary) {
            panel = new Panel(screen, QString("panel%1").arg(m_panels.size()));
            m_panels.insert(screen, panel);
            panel->show();
        }
    }

    initRemoteConfig();
    connect(m_screenManager, &ScreensManager::screenAdded, this, [&](Screen *screen){
        if(!m_panels.contains(screen)) {
            panel = new Panel(screen, QString("panel%1").arg(m_panels.size()));
            m_panels.insert(screen, panel);
            panel->show();
        }
    });
    connect(m_screenManager, &ScreensManager::screenRemoved, this, [&](Screen *screen){
        if(m_panels.contains(screen)) {
            delete m_panels.take(screen);
        }
    });
}

void Shell::initRemoteConfig()
{
    m_remoteConfig = new RemoteConfig(this);
    QString display = QCoreApplication::instance()->property("display").toString();
    QUrl address(QStringLiteral("local:ukui-panel-config-")  + QString(qgetenv("USER")) + display);
    m_qroHost.setHostUrl(address);
    qDebug() << "Init remote status object:" << m_qroHost.enableRemoting<RemoteConfigSourceAPI>(m_remoteConfig);
}
