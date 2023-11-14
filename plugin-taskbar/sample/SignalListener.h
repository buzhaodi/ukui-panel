//
// Created by hxf on 9/25/23.
//

#pragma once

#include <QObject>
#include <QDBusInterface>

#define SERVICE_NAME "org.ukui.panel.signalforwarding"

class SignalListener : public QObject {
    Q_OBJECT
public slots:
    void start(const QVariant &);
    void printMsg(QDBusVariant winId);
public:
    QDBusInterface *iface = nullptr;
};

