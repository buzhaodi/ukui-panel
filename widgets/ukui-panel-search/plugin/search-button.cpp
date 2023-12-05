
#include "search-button.h"

#include <QDBusInterface>
#include <QDBusConnection>
#include <QDebug>

SearchButton::SearchButton(QObject *parent) : QObject(parent)
{
}

void SearchButton::openUkuiSearch()
{
    QDBusInterface interface(QStringLiteral("com.ukui.search.service"), QStringLiteral("/"), QStringLiteral("org.ukui.search.service"), QDBusConnection::sessionBus());
    interface.asyncCall(QStringLiteral("mainWindowSwitch"));
}
