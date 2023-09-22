
#ifndef UKUI_PANEL_CONFIG_H
#define UKUI_PANEL_CONFIG_H

#include <QObject>
#include <QString>
#include <QVariant>

namespace UkuiPanel {

class ConfigPrivate;

class Config : public QObject
{
    Q_OBJECT
public:
    enum Type {
        Json,
        Ini
    };

    explicit Config(const QString &filename, QObject *parent = nullptr);
    Q_INVOKABLE QString filename() const;
    Q_INVOKABLE virtual Config::Type type() const = 0;

    Q_INVOKABLE virtual QVariant getValue(const QString &key) const = 0;
    Q_INVOKABLE virtual void setValue(const QString &key, const QVariant &value) = 0;

    Q_INVOKABLE virtual void forceSync() const = 0;

Q_SIGNALS:
    void configChanged(const QString &key);

private:
    ConfigPrivate *d {nullptr};
};

} // UkuiPanel

#endif //UKUI_PANEL_CONFIG_H
