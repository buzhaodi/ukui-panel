/* BEGIN_COMMON_COPYRIGHT_HEADER
 * (c)LGPL2+
 *
 * Copyright: 2010-2011 Razor team
 * Authors:
 *   Alexander Sokoloff <sokoloff.a@gmail.com>
 *
 * Copyright: 2019 Tianjin KYLIN Information Technology Co., Ltd. *
 *
 * This program or library is free software; you can redistribute it
 * and/or modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 * You should have received a copy of the GNU Lesser General
 * Public License along with this library; if not, write to the
 * Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301 USA
 *
 * END_COMMON_COPYRIGHT_HEADER */

#include "ukuipanelapplication.h"
#include <QTranslator>
#include <QElapsedTimer>
#include <QTimer>
#include <QLockFile>
#include <QScreen>
#include <QWindow>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <syslog.h>
#include <QStandardPaths>
#include <QDateTime>
#include <QMutex>
#include <QFile>
#include <QDir>
#include <X11/Xlib.h>
#include <ukui-log4qt.h>

int main(int argc, char *argv[])
{
    if (!qEnvironmentVariableIsSet("UKUI_PANEL_REPLACEMENT"))
        initUkuiLog4qt("ukui-panel");
    qDebug()<<"Main :: ukui-panel start"<<QDateTime::currentDateTime();
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);

#if (QT_VERSION >= QT_VERSION_CHECK(5, 14, 0))
    QApplication::setHighDpiScaleFactorRoundingPolicy(Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);
#endif
    const bool preview = qEnvironmentVariableIsSet("UKUI_PANEL_PREVIEW");
    QString lockDirectory = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if (lockDirectory.isEmpty())
        lockDirectory = QDir::homePath() + "/.config";
    QLockFile lock(lockDirectory + "/ukui-panel-replacement-" +
                   QString::fromLocal8Bit(qgetenv("WAYLAND_DISPLAY")).replace('/', '_') + ".lock");
    if (!preview && !lock.tryLock(0)) {
        qCritical() << "Could not acquire the replacement panel session lock";
        return 1;
    }

    UKUIPanelApplication app(argc, argv);
    QGuiApplication::setFallbackSessionManagementEnabled(!preview);
    QGuiApplication::setQuitOnLastWindowClosed(false);

    QElapsedTimer elapsed;
    elapsed.start();
    QTimer heartbeat;
    heartbeat.setInterval(500);
    QObject::connect(&heartbeat, &QTimer::timeout, &app, [&elapsed, preview] {
        const auto interval = elapsed.restart();
        if (interval > 1500)
            qWarning() << "Panel event loop delay in milliseconds:" << interval;
        if (!preview || !qEnvironmentVariableIsSet("UKUI_PANEL_DIAGNOSTICS"))
            return;
        for (auto *window : QGuiApplication::topLevelWindows()) {
            if (window->title() == QStringLiteral("UKUI Panel"))
                qInfo() << "Panel heartbeat:" << window->isVisible() << window->isExposed()
                        << window->geometry();
        }
    });
    heartbeat.start();
    QObject::connect(&app, &QGuiApplication::screenAdded, &app, [](QScreen *screen) {
        qInfo() << "Panel screen added:" << screen->name();
    });
    QObject::connect(&app, &QGuiApplication::screenRemoved, &app, [](QScreen *screen) {
        qInfo() << "Panel screen removed:" << screen->name();
    });
    return app.exec();
}
