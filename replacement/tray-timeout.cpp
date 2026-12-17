#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusVariant>
#include <QDBusVirtualObject>
#include <QTimer>
#include <QDebug>

class SlowTray final : public QDBusVirtualObject
{
public:
    QString introspect(const QString &) const override { return {}; }

    bool handleMessage(const QDBusMessage &request, const QDBusConnection &bus) override
    {
        if (request.interface() != "org.freedesktop.DBus.Properties" || request.member() != "Get")
            return false;
        const QString property = request.arguments().value(1).toString();
        if (property == "IconThemePath" || property == "ToolTip") {
            qInfo() << "Holding property reply:" << property;
            return true;
        }

        QVariant value;
        if (property == "Id" || property == "Title")
            value = QStringLiteral("UKUI panel timeout smoke");
        else if (property == "Status")
            value = QStringLiteral("Active");
        else if (property == "IconName")
            value = QStringLiteral("dialog-information");
        else if (property == "Menu")
            value = QVariant::fromValue(QDBusObjectPath("/NO_DBUSMENU"));
        else
            return bus.send(request.createErrorReply("org.freedesktop.DBus.Error.UnknownProperty", property));

        return bus.send(request.createReply(QVariant::fromValue(QDBusVariant(value))));
    }
};

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    auto bus = QDBusConnection::sessionBus();
    SlowTray tray;
    const auto service = QStringLiteral("org.kde.StatusNotifierItem-%1-1").arg(app.applicationPid());
    if (!bus.registerService(service) || !bus.registerVirtualObject("/StatusNotifierItem", &tray))
        return 1;

    auto registration = QDBusMessage::createMethodCall("org.kde.StatusNotifierWatcher",
        "/StatusNotifierWatcher", "org.kde.StatusNotifierWatcher", "RegisterStatusNotifierItem");
    registration << service;
    if (bus.call(registration, QDBus::Block, 1500).type() == QDBusMessage::ErrorMessage)
        return 2;

    QTimer::singleShot(5000, &app, &QCoreApplication::quit);
    return app.exec();
}
