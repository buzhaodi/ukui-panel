
#include "start-menu-button.h"

#include <QDBusInterface>
#include <QDBusConnection>
#include <QDebug>
#include <QAction>
#include <QDBusReply>

StartMenuButton::StartMenuButton(QObject *parent) : QObject(parent)
{
    qRegisterMetaType<QList<QAction*>>();
    loadUserAction();
    loadPowerAction();
}

void StartMenuButton::openStartMenu()
{
    QDBusInterface interface("org.ukui.menu", "/org/ukui/menu", "org.ukui.menu", QDBusConnection::sessionBus());
    interface.asyncCall(QStringLiteral("WinKeyResponse"));
}

void StartMenuButton::execSessionAction(const QString &action)
{
    QDBusInterface sessionManager("org.gnome.SessionManager", "/org/gnome/SessionManager",
                                  "org.gnome.SessionManager", QDBusConnection::sessionBus());
    sessionManager.asyncCall(action);
}

void StartMenuButton::loadUserAction()
{
    bool hasMultipleUsers {false}, canSwitch {false};

    // sessionManager
    QDBusInterface sessionManager("org.gnome.SessionManager", "/org/gnome/SessionManager",
                                  "org.gnome.SessionManager", QDBusConnection::sessionBus());

    QDBusReply<bool> reply = sessionManager.call(QStringLiteral("canSwitch"));
    canSwitch = (reply.isValid() && reply.value());

    if (canSwitch) {
        QDBusInterface interface("org.freedesktop.Accounts", "/org/freedesktop/Accounts",
                                 "org.freedesktop.DBus.Properties", QDBusConnection::systemBus());
        reply = interface.call(QStringLiteral("Get"), QStringLiteral("org.freedesktop.Accounts"), QStringLiteral("HasMultipleUsers"));
        hasMultipleUsers = (reply.isValid() && reply.value());

        if (hasMultipleUsers) {
            m_userActions << new QAction(tr("Switch user"), this);
            connect(m_userActions.last(), &QAction::triggered, this, [this] {
                execSessionAction(QStringLiteral("switchUser"));
            });
        }
    }

    reply = sessionManager.call(QStringLiteral("canLogout"));
    if (reply.isValid() && reply.value()) {
        m_userActions << new QAction(tr("Log Out"), this);
        connect(m_userActions.last(), &QAction::triggered, this, [this] {
            execSessionAction(QStringLiteral("logout"));
        });
    }
}

void StartMenuButton::loadPowerAction()
{
    QDBusInterface sessionManager("org.gnome.SessionManager", "/org/gnome/SessionManager",
                                  "org.gnome.SessionManager", QDBusConnection::sessionBus());

    QDBusReply<bool> reply = sessionManager.call(QStringLiteral("canHibernate"));
    if (reply.isValid() && reply.value()) {
        m_powerActions << new QAction(tr("Hibernate"), this);
        connect(m_powerActions.last(), &QAction::triggered, this, [this] {
            execSessionAction(QStringLiteral("hibernate"));
        });
    }

    reply = sessionManager.call(QStringLiteral("canSuspend"));
    if (reply.isValid() && reply.value()) {
        m_powerActions << new QAction(tr("Suspend"), this);
        connect(m_powerActions.last(), &QAction::triggered, this, [this] {
            execSessionAction(QStringLiteral("suspend"));
        });
    }

    reply = sessionManager.call(QStringLiteral("canReboot"));
    if (reply.isValid() && reply.value()) {
        m_powerActions << new QAction(tr("Reboot"), this);
        connect(m_powerActions.last(), &QAction::triggered, this, [this] {
            execSessionAction(QStringLiteral("reboot"));
        });
    }

    reply = sessionManager.call(QStringLiteral("canPowerOff"));
    if (reply.isValid() && reply.value()) {
        m_powerActions << new QAction(tr("Power Off"), this);
        connect(m_powerActions.last(), &QAction::triggered, this, [this] {
            execSessionAction(QStringLiteral("powerOff"));
        });
    }
}
