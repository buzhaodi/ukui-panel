

#include "shell.h"
#include "panel.h"

#include <QScreen>
#include <QGuiApplication>

using namespace UkuiPanel;

Shell::Shell(QObject *parent) : QObject(parent)
{
    m_remoteConfig = new RemoteConfig(this);
    m_qroHost.setHostUrl(QUrl(QStringLiteral("local:ukui-panel-config")));
    qDebug() << "Init remote status object:" << m_qroHost.enableRemoting<RemoteConfigSourceAPI>(m_remoteConfig);
}

void Shell::start()
{
    QScreen *primary = QGuiApplication::primaryScreen();
    m_panels.insert(primary, new Panel(primary, "panel0"));

    auto view = m_panels.value(primary);
    view->show();
}
