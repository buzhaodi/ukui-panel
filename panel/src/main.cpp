#include <QGuiApplication>
#include <QApplication>

#include <QLocale>
#include <QTranslator>
#include <QDebug>

#include "qtsingleapplication.h"
#include "shell.h"
#include "log-utils.h"

void loadTranslation() {
    const QString dir = PANEL_TRANSLATION_DIR;
    const QString prefix = "panel_";
    const QString locale = QLocale::system().name();
    const QString fileName = dir + prefix + locale;

    qDebug() << "loadTranslation:" << dir << locale << fileName;

    auto translator = new QTranslator(QCoreApplication::instance());
    if (translator->load(fileName)) {
        QCoreApplication::installTranslator(translator);

    } else {
        translator->deleteLater();
    }
}

int main(int argc, char *argv[])
{
#ifndef PANEL_DISABLE_LOG_FILE
    LogUtils::initLogFile("ukui-panel");
    qInstallMessageHandler(LogUtils::messageOutput);
#endif

    QCoreApplication::setApplicationName("ukui-panel");
    QCoreApplication::setOrganizationName("ukui");
    QCoreApplication::setOrganizationDomain("ukui.org");
    QCoreApplication::setApplicationVersion("4.1.0.0");

#if QT_VERSION >= QT_VERSION_CHECK(5, 6, 0)
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QCoreApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
#endif
#if QT_VERSION >= QT_VERSION_CHECK(5, 14, 0)
    QGuiApplication::setHighDpiScaleFactorRoundingPolicy(Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);
#endif

    QString sessionType(qgetenv("XDG_SESSION_TYPE"));
    QString displayEnv = (sessionType == "wayland") ? QLatin1String("WAYLAND_DISPLAY") : QLatin1String("DISPLAY");
    QString display(qgetenv(displayEnv.toUtf8().data()));
    QString appid = QString("ukui-panel-%1").arg(display);
    qDebug() << "ukui-panel start on display:" << display << "displayEnv:" << displayEnv << "sessionType:" << sessionType;
    if(sessionType == "wayland") {
        qputenv("QT_WAYLAND_DISABLE_FIXED_POSITIONS", "true");
    }

    QtSingleApplication app(appid, argc, argv);
    if (app.isRunning()) {
        qDebug() << "ukui-panel is running.";
        return 0;
    }

    // --_-- //
    QCoreApplication::instance()->setProperty("display", display);
    QCoreApplication::instance()->setProperty("displayEnv", displayEnv);

    loadTranslation();

    UkuiPanel::Shell *shell = new UkuiPanel::Shell;
    shell->start();

    return QtSingleApplication::exec();
}
