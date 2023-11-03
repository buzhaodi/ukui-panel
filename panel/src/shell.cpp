

#include "shell.h"
#include "panel.h"

#include <QScreen>
#include <QGuiApplication>
#include "config-loader.h"

using namespace UkuiPanel;

Shell::Shell(QObject *parent) : QObject(parent)
{

}

void Shell::start()
{
    QScreen *primary = QGuiApplication::primaryScreen();
    auto panel = new Panel(primary, "panel0");
    m_panels.insert(primary, panel);
    panel->show();
    for(QScreen * screen : qApp->screens()) {
        if(screen != primary) {
            panel = new Panel(screen, QString("panel%1").arg(m_panels.size()));
            m_panels.insert(screen, panel);
            panel->show();
        }
    }

    initRemoteConfig();

    connect(qApp, &QGuiApplication::screenAdded, this, [&](QScreen *screen){
        if(!m_panels.contains(screen)) {
            panel = new Panel(screen, QString("panel%1").arg(m_panels.size()));
            m_panels.insert(screen, panel);
            panel->show();
        }
    });
    connect(qApp, &QGuiApplication::screenRemoved, this, [&](QScreen *screen){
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
