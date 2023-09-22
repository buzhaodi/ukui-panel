

#ifndef UKUI_PANEL_INI_CONFIG_H
#define UKUI_PANEL_INI_CONFIG_H

#include "config.h"

class QSettings;

namespace UkuiPanel {

class IniConfigPrivate;

class IniConfig : public Config
{
    Q_OBJECT
public:
    explicit IniConfig(const QString &filename, QObject *parent = nullptr);

    Type type() const override;
    QVariant getValue(const QString &key) const override;
    void setValue(const QString &key, const QVariant &value) override;

    void forceSync() const override;

    QSettings *settings() const;

private:
    IniConfigPrivate *d {nullptr};
};

} // UkuiPanel

#endif //UKUI_PANEL_INI_CONFIG_H
