
#include "config.h"

#include <QFile>
//#include <QFileSystemWatcher>
//#include <QFileSelector>

namespace UkuiPanel {

class ConfigPrivate
{
public:
    explicit ConfigPrivate(Config *q);

//    static void initWatcher();
//    QFileSystemWatcher *watcher {nullptr};
    QString filename;
};

ConfigPrivate::ConfigPrivate(Config *q)
{

}

Config::Config(const QString &filename, QObject *parent) : QObject(parent), d(new ConfigPrivate(this))
{
    d->filename = filename;
}

QString Config::filename() const
{
    return d->filename;
}

} // UkuiPanel
