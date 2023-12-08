
#include "task-view-button.h"

#include <QDBusInterface>
#include <QDBusConnection>
#include <QDebug>

TaskViewButton::TaskViewButton(QObject *parent) : QObject(parent)
{
}

void TaskViewButton::showTaskView()
{
    QDBusInterface interface(QStringLiteral("org.ukui.KWin"), QStringLiteral("/MultitaskView"), QStringLiteral("org.kde.KWin.MultitaskView"), QDBusConnection::sessionBus());
    interface.asyncCall(QStringLiteral("show"));
}
