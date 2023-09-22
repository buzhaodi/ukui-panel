
#include "ini-config.h"

#include <QSettings>
#include <QDebug>

namespace UkuiPanel {

class IniConfigPrivate
{
public:
    explicit IniConfigPrivate(IniConfig *q);
    QSettings *settings {nullptr};
};

IniConfigPrivate::IniConfigPrivate(IniConfig *q)
{
    settings = new QSettings(q->filename(), QSettings::IniFormat, q);
}

// ===== IniConfig ===== //
IniConfig::IniConfig(const QString &filename, QObject *parent) : Config(filename, parent), d(new IniConfigPrivate(this))
{

}

Config::Type IniConfig::type() const
{
    return Ini;
}

QVariant IniConfig::getValue(const QString &key) const
{
    if (d->settings) {
        return d->settings->value(key);
    }

    return {};
}

void IniConfig::setValue(const QString &key, const QVariant &value)
{
    if (d->settings) {
        d->settings->setValue(key, value);
        Q_EMIT configChanged(key);
    }
}

void IniConfig::forceSync() const
{
    if (d->settings) {
        d->settings->sync();
    }
}

QSettings *IniConfig::settings() const
{
    return d->settings;
}


} // UkuiPanel
