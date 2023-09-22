

#include "shell.h"
#include "panel.h"

#include <QScreen>
#include <QGuiApplication>

using namespace UkuiPanel;

Shell::Shell(QObject *parent) : QObject(parent)
{

}

void Shell::start()
{
    QScreen *primary = QGuiApplication::primaryScreen();
    m_panels.insert(primary, new Panel(primary, "panel0"));

    auto view = m_panels.value(primary);
    view->show();
}
