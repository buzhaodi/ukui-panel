
#include "start-menu-button.h"

#include <QDBusInterface>
#include <QDBusConnection>
#include <QDebug>

StartMenuButton::StartMenuButton(QObject *parent) : QObject(parent)
{

}

void StartMenuButton::openStartMenu()
{
    QDBusInterface interface("org.ukui.menu", "/org/ukui/menu", "org.ukui.menu", QDBusConnection::sessionBus());
    interface.asyncCall("WinKeyResponse");
}
