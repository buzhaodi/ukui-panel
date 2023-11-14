//
// Created by hxf on 9/21/23.
//
#include "signalforwarding.h"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusError>
#include <QApplication>

#define SERVICE_NAME "org.ukui.panel.signalforwarding"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    SignalForwarding sf(&app);
    QDBusConnection::sessionBus().registerObject("/", &app);
    if (!QDBusConnection::sessionBus().registerService(SERVICE_NAME)) {
        fprintf(stderr, "%s\n",
                qPrintable(QDBusConnection::sessionBus().lastError().message()));
        exit(1);
    }
    return app.exec();
}