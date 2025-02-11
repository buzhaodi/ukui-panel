//
// Created by iaom on 2025/1/24.
//

#include "desktop.h"

#include <config-loader.h>
#include <QTimer>
#include <window-helper.h>

namespace UkuiPanel {
Q_LOGGING_CATEGORY(PANEL_DESKTOP, "org.ukui.panel.desktop")
#define DESKTOP_CONFIG_VERSION "1.0"
static const QString DEFAULT_WALLPAPER_WIDGET = QStringLiteral("org.ukui.wallpaper");
static const QString DEFAULT_DESKTOPVIEW_WIDGET = QStringLiteral("org.ukui.desktopView");

Desktop::Desktop(Screen* screen, int id, QWindow* parent): IslandView(QStringLiteral("desktop"),
                                                                      QStringLiteral("ukui-panel")), m_id(id)
{
    rootContext()->setContextProperty("desktop", this);
    setColor(Qt::transparent);
    m_windowProxy = new UkuiQuick::WindowProxy(this);
    m_windowProxy->setWindowType(UkuiQuick::WindowType::Desktop);
    initMainContainer();
    setDesktopScreen(screen);
    initConfig();
    loadWidgets();
    loadMainViewItem();
    show();
    qDebug() << mainView()->widgets();
}

void Desktop::setDesktopScreen(Screen* screen)
{
    if (!screen || screen == m_screen) {
        return;
    }

    if (m_screen) {
        m_screen->disconnect(this);
    }

    m_screen = screen;
    setScreen(screen->internal());
    mainView()->setScreen(screen->internal());
    updateGeometry();
    connect(screen, &Screen::geometryChanged, this, &Desktop::updateGeometry);
}

QString Desktop::wallpaper() const
{
    return m_wallpaperWidget;
}

QString Desktop::desktopView() const
{
    return m_desktopViewWidget;
}

void Desktop::setWallpaperWidget(const QString&id)
{
    qCDebug(PANEL_DESKTOP) << "Setting wallpaper to:" << id;
    //移除旧插件
    for (auto widget: mainView()->widgets()) {
        if (widget->id() == m_wallpaperWidget) {
            mainView()->addDisableInstance(widget->instanceId());
        }
    }

    int instanceId = -1;
    for (auto config: mainView()->config()->children(QStringLiteral("widgets"))) {
        if (config->getValue(QStringLiteral("id")).toString() == id) {
            instanceId = config->id().toInt();
            break;
        }
    }
    if (instanceId >= 0) {
        mainView()->removeDisableInstance(instanceId);
        mainView()->addWidget(id, instanceId);
    } else {
        mainView()->addWidget(id, mainView()->config()->children(QStringLiteral("widgets")).count());
    }

    m_wallpaperWidget = id;
    mainView()->config()->setValue(QStringLiteral("currentDesktopViewWidgetId"), m_wallpaperWidget);
}

void Desktop::setDesktopViewWidget(const QString& id)
{
    qCDebug(PANEL_DESKTOP) << "Setting desktop view to:" << id;
    //移除旧插件
    for (auto widget: mainView()->widgets()) {
        if (widget->id() == m_desktopViewWidget) {
            mainView()->addDisableInstance(widget->instanceId());
        }
    }

    int instanceId = -1;
    for (auto config: mainView()->config()->children(QStringLiteral("widgets"))) {
        if (config->getValue(QStringLiteral("id")).toString() == id) {
            instanceId = config->id().toInt();
            break;
        }
    }
    if (instanceId >= 0) {
        mainView()->removeDisableInstance(instanceId);
        mainView()->addWidget(id, instanceId);
    } else {
        mainView()->addWidget(id, mainView()->config()->children(QStringLiteral("widgets")).count());
    }

    m_desktopViewWidget = id;
    mainView()->config()->setValue(QStringLiteral("currentDesktopViewWidgetId"), m_desktopViewWidget);
}

void Desktop::primaryScreenChanged(Screen* screen)
{
}

void Desktop::initMainContainer()
{
    const QString defaultViewId = QStringLiteral("org.ukui.desktop");
    UkuiQuick::WidgetContainer::widgetLoader().addWidgetSearchPath(QStringLiteral(":/ukui-panel"));

    if (!loadMainViewWithoutItem(defaultViewId, m_id)) {
        // 全部使用默认配置
        auto metadata = UkuiQuick::WidgetMetadata(QStringLiteral(":/ukui-panel/org.ukui.desktop"));
        auto cont = new UkuiQuick::WidgetContainer(metadata, this);
        cont->setConfig(UkuiQuick::ConfigLoader::getConfig(QStringLiteral("desktop")));
        setMainView(cont);
    }
    mainView()->setHosts(UkuiQuick::WidgetMetadata::Host::Wallpaper | UkuiQuick::WidgetMetadata::Host::DesktopView);
}

void Desktop::updateGeometry()
{
    m_windowProxy->setGeometry(m_screen->geometry());
}

void Desktop::initConfig()
{
    config()->setValue("desktopConfigVersion", DESKTOP_CONFIG_VERSION);
    auto mainViewConfig = mainView()->config();
    mainViewConfig->addGroupInfo(QStringLiteral("widgets"), QStringLiteral("instanceId"));
    if (mainViewConfig->children(QStringLiteral("widgets")).isEmpty()) {
        QVariantMap wData;
        wData.insert(QStringLiteral("id"), DEFAULT_WALLPAPER_WIDGET);
        wData.insert(QStringLiteral("instanceId"), mainViewConfig->children(QStringLiteral("widgets")).count());
        mainViewConfig->addChild(QStringLiteral("widgets"), wData);
        mainViewConfig->setValue(QStringLiteral("currentWallpaperWidgetId"), DEFAULT_WALLPAPER_WIDGET);

        wData.insert(QStringLiteral("id"), DEFAULT_DESKTOPVIEW_WIDGET);
        wData.insert(QStringLiteral("instanceId"), mainViewConfig->children(QStringLiteral("widgets")).count());
        mainViewConfig->addChild(QStringLiteral("widgets"), wData);
        mainViewConfig->setValue(QStringLiteral("currentDesktopViewWidgetId"), QStringLiteral("org.ukui.desktopView"));
    }

    m_wallpaperWidget = mainViewConfig->getValue(QStringLiteral("currentWallpaperWidgetId")).toString();
    m_desktopViewWidget = mainViewConfig->getValue(QStringLiteral("currentDesktopViewWidgetId")).toString();
}

void Desktop::loadWidgets()
{
    for (auto config: mainView()->config()->children(QStringLiteral("widgets"))) {
        //壁纸插件
        if (config->getValue(QStringLiteral("id")).toString() == m_wallpaperWidget) {
            mainView()->addWidget(m_wallpaperWidget, config->id().toInt());
        }
        //桌面视图插件
        if (config->getValue(QStringLiteral("id")).toString() == m_desktopViewWidget) {
            mainView()->addWidget(m_desktopViewWidget, config->id().toInt());
        }
        if (mainView()->widgets().count() == 2) {
            break;
        }
    }
}
}
