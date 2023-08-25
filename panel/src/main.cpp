#include <QGuiApplication>
#include <QApplication>

#include <QLocale>
#include <QTranslator>
#include <QDebug>

#include "shell.h"
#include "log-utils.h"

void loadTranslation() {
    const QString dir = ":/i18n/";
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
    LogUtils::initLogFile("ukui-panel");
    qInstallMessageHandler(LogUtils::messageOutput);
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
#endif
    QApplication app(argc, argv);

    loadTranslation();

    UkuiPanel::Shell *shell = new UkuiPanel::Shell;
    shell->start();

    return QApplication::exec();
}
