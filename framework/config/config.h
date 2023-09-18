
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
    QString filename() const;
    virtual Config::Type type() const = 0;

    virtual QVariant getValue(const QString &key) const = 0;
    virtual void setValue(const QString &key, QVariant &value) = 0;

    virtual void forceSync() const = 0;

Q_SIGNALS:
    void configChanged(const QString &key);

private:
    ConfigPrivate *d {nullptr};
};

} // UkuiPanel

#endif //UKUI_PANEL_CONFIG_H
