

#include "panel.h"
#include <QUrl>
#include <windowmanager/windowmanager.h>
#include <KWindowSystem>

#include "widget.h"
#include "widget-loader.h"
#include "widget-item.h"
#include "widget-config-loader.h"

#define DEFAULT_PANEL_SIZE 48
static const QString PANEL_SIZE_KEY = QStringLiteral("panelSize");
static const QString WIDGETS_KEY = QStringLiteral("widgets");
static const QStringList DEFAULT_LOADING_WIDGETS = {"org.ukui.menu.starter", "org.ukui.panel.taskManager", "org.ukui.systemTray"};

namespace UkuiPanel {

Panel::Panel(QScreen *screen, const QString &id, QWindow *parent) : SharedEngineView(parent), m_screen(screen)
{
    m_id = id;
    m_config = ConfigLoader::loadConfig(m_id, "ukui-panel");
    connect(m_screen, &QScreen::geometryChanged, this, &Panel::onScreenGeometryChanged);
    setResizeMode(SharedEngineView::SizeRootObjectToView);
    setFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    KWindowSystem::setType(this->winId(), NET::Dock);

    kdk::WindowManager::setOnAllDesktops(this->winId());
    initGeomtry();

    const QUrl url(QStringLiteral("qrc:/main.qml"));
    setSource(url);
    initWidgets();
}

QRect Panel::refreshRect()
{
    QRect screenGeometry = m_screen->geometry();
    switch (m_position) {
        case Bottom:
            KWindowSystem::setExtendedStrut(winId(),
                    /* Left   */  0, 0, 0,
                    /* Right  */  0, 0, 0,
                    /* Top    */  0, 0, 0,
                    /* Bottom */  this->height(), geometry().left(), geometry().right()
            );
            return screenGeometry.adjusted(0, screenGeometry.height() - this->height(), 0, 0);
        case Left:
            KWindowSystem::setExtendedStrut(winId(),
                    /* Left   */  this->width(), geometry().top(), geometry().bottom(),
                    /* Right  */  0, 0, 0,
                    /* Top    */  0, 0, 0,
                    /* Bottom */  0, 0, 0
            );
            return screenGeometry.adjusted(0, 0, this->width() - screenGeometry.width(), 0);
        case Top:
            KWindowSystem::setExtendedStrut(winId(),
                    /* Left   */  0, 0, 0,
                    /* Right  */  0, 0, 0,
                    /* Top    */  this->height(), geometry().left(), geometry().right(),
                    /* Bottom */  0, 0, 0
            );
            return screenGeometry.adjusted(0, 0, 0, this->height() - screenGeometry.height());
        case Right:
            KWindowSystem::setExtendedStrut(winId(),
                    /* Left   */  0, 0, 0,
                    /* Right  */  this->width(), geometry().top(), geometry().bottom(),
                    /* Top    */  0, 0, 0,
                    /* Bottom */  0, 0, 0
            );
            return screenGeometry.adjusted(screenGeometry.width() - this->width(), 0, 0, 0);
    };
}

void Panel::onScreenGeometryChanged(const QRect &geometry)
{
    Q_UNUSED(geometry)
    kdk::WindowManager::setGeometry(this, refreshRect());
}

void Panel::initWidgets()
{
    QStringList loadingWidgets = DEFAULT_LOADING_WIDGETS;
    QVariant widgets = m_config->getValue(WIDGETS_KEY);
    if(widgets.isNull()) {
        m_config->setValue(WIDGETS_KEY, DEFAULT_LOADING_WIDGETS);
    } else {
        loadingWidgets = widgets.toStringList();
    }
    if(!m_container) {
        m_container = new WidgetContainer("ukui-panel", m_id, this);
    }

    UkuiPanel::WidgetLoader loader;
    for (const auto &id : loadingWidgets) {
        UkuiPanel::Widget *widget = loader.loadWidget(id);
        if (!widget) {
            continue;
        }
        m_container->addWidget(widget);
        UkuiPanel::WidgetItem *widgetItem = UkuiPanel::WidgetItem::itemForWidget(widget);
        if (!widgetItem) {
            continue;
        }
        widgetItem->setParentItem(rootObject());
    }
}

void Panel::changeScreen(QScreen *screen)
{
    disconnect(m_screen, &QScreen::geometryChanged, this, &Panel::onScreenGeometryChanged);
    m_screen = screen;
    connect(m_screen, &QScreen::geometryChanged, this, &Panel::onScreenGeometryChanged);
    initGeomtry();
}

void Panel::initGeomtry()
{
    QVariant size = m_config->getValue(PANEL_SIZE_KEY);
    int panelSize = DEFAULT_PANEL_SIZE;
    if(size.isNull()) {
        m_config->setValue(PANEL_SIZE_KEY, DEFAULT_PANEL_SIZE);
    } else {
        panelSize = size.toInt();
    }

    resize(m_screen->geometry().width(), panelSize);
    kdk::WindowManager::setGeometry(this, refreshRect());
}
} // UkuiPanel
