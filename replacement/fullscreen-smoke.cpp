#include <QApplication>
#include <QLabel>
#include <QScreen>
#include <QTimer>
#include <QWindow>
#include <QDebug>

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    app.setApplicationName("ukui-panel-fullscreen-smoke");
    const auto screens = app.screens();
    if (screens.size() < 2) {
        qCritical() << "Connect a second screen before running this fullscreen smoke test";
        return 2;
    }
    auto *secondary = screens.at(1);
    for (auto *screen : screens) {
        if (screen != app.primaryScreen()) {
            secondary = screen;
            break;
        }
    }

    if (argc > 1) {
        const QString output = QString::fromLocal8Bit(argv[1]);
        secondary = nullptr;
        for (auto *screen : screens) {
            if (screen->name() == output) {
                secondary = screen;
                break;
            }
        }
        if (!secondary) {
            qCritical() << "Unknown output:" << output;
            return 2;
        }
    }

    QLabel window(QStringLiteral("任务栏全屏测试 · 将自动关闭"));
    window.setWindowTitle(QStringLiteral("UKUI fullscreen smoke test"));
    window.resize(340, 120);
    window.winId();
    window.windowHandle()->setScreen(secondary);
    window.move(secondary->geometry().center() - window.rect().center());
    window.show();

    QTimer timer;
    int transitions = 0;
    QObject::connect(&timer, &QTimer::timeout, &app, [&] {
        if (transitions == 8) {
            window.close();
            app.quit();
            return;
        }
        if (transitions % 2 == 0)
            window.showFullScreen();
        else
            window.showNormal();
        ++transitions;
        qInfo() << app.platformName() << "fullscreen transition" << transitions
                << secondary->name() << window.isFullScreen();
    });
    timer.start(1000);
    return app.exec();
}
