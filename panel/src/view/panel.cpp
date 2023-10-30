

#include "panel.h"
#include <QUrl>
#include <windowmanager/windowmanager.h>
#include <KWindowSystem>
#include <QPushButton>

#include "widget.h"
#include "widget-loader.h"
#include "widget-item.h"
#include "config-loader.h"
#include "widget-container-item.h"

#define DEFAULT_PANEL_SIZE 48
static const QString PANEL_SIZE_KEY = QStringLiteral("panelSize");
static const QString WIDGETS_KEY = QStringLiteral("widgets");
static const QStringList DEFAULT_LOADING_WIDGETS = {"org.ukui.menu.starter", "org.ukui.panel.taskManager", "org.ukui.systemTray", "org.ukui.panel.calendar"};

namespace UkuiPanel {

Panel::Panel(QScreen *screen, const QString &id, QWindow *parent) : SharedEngineView(parent), m_screen(screen)
{
    m_id = id;
    m_config = ConfigLoader::getGlobalConfig("panel", "ukui-panel");
    connect(m_screen, &QScreen::geometryChanged, this, &Panel::onScreenGeometryChanged);

    setColor(Qt::transparent);
    setResizeMode(SharedEngineView::SizeRootObjectToView);
    setFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);

    KWindowSystem::setType(this->winId(), NET::Dock);
    kdk::WindowManager::setOnAllDesktops(this->winId());

    updateGeometry();

    const QUrl url(QStringLiteral("qrc:/main.qml"));
    setSource(url);
    initContainer();
    initWidgets();

    QPushButton *button = new QPushButton();
    button->resize(200, 100);
    connect(button, &QPushButton::clicked, this, [this] {
        if (m_position == Panel::Bottom) {
            setPosition(Panel::Left);
        } else {
            setPosition(Panel::Bottom);
        }
    });
    button->show();
}

QRect Panel::refreshRect()
{
    QVariant size = m_config->getValue(PANEL_SIZE_KEY);
    int panelSize = DEFAULT_PANEL_SIZE;
    if(size.isNull()) {
        m_config->setValue(PANEL_SIZE_KEY, DEFAULT_PANEL_SIZE);
    } else {
        panelSize = size.toInt();
    }

    QRect screenGeometry = m_screen->geometry(), panelRect;
    switch (m_position) {
        case Bottom:
            panelRect = screenGeometry.adjusted(0, screenGeometry.height() - panelSize, 0, 0);
            KWindowSystem::setExtendedStrut(winId(),
                    /* Left   */  0, 0, 0,
                    /* Right  */  0, 0, 0,
                    /* Top    */  0, 0, 0,
                    /* Bottom */  panelRect.height(), panelRect.left(), panelRect.right()
            );
            break;
        case Left:
            panelRect = screenGeometry.adjusted(0, 0, panelSize - screenGeometry.width(), 0);
            KWindowSystem::setExtendedStrut(winId(),
                    /* Left   */  panelRect.width(), panelRect.top(), panelRect.bottom(),
                    /* Right  */  0, 0, 0,
                    /* Top    */  0, 0, 0,
                    /* Bottom */  0, 0, 0
            );
            break;
        case Top:
            panelRect = screenGeometry.adjusted(0, 0, 0, panelSize - screenGeometry.height());
            KWindowSystem::setExtendedStrut(winId(),
                    /* Left   */  0, 0, 0,
                    /* Right  */  0, 0, 0,
                    /* Top    */  panelRect.height(), panelRect.left(), panelRect.right(),
                    /* Bottom */  0, 0, 0
            );
            break;
        case Right:
            panelRect =  screenGeometry.adjusted(screenGeometry.width() - panelSize, 0, 0, 0);
            KWindowSystem::setExtendedStrut(winId(),
                    /* Left   */  0, 0, 0,
                    /* Right  */  panelRect.width(), panelRect.top(), panelRect.bottom(),
                    /* Top    */  0, 0, 0,
                    /* Bottom */  0, 0, 0
            );
            break;
    }

    return panelRect;
}

void Panel::onScreenGeometryChanged(const QRect &geometry)
{
    Q_UNUSED(geometry)
    updateGeometry();
}

void Panel::initWidgets()
{
    if (!m_container) {
        return;
    }

    QStringList loadingWidgets = DEFAULT_LOADING_WIDGETS;
    QVariant widgets = m_config->getValue(WIDGETS_KEY);
    if(widgets.isNull()) {
        m_config->setValue(WIDGETS_KEY, DEFAULT_LOADING_WIDGETS);
    } else {
        loadingWidgets = widgets.toStringList();
    }

    WidgetLoader loader;
    for (const auto &id : loadingWidgets) {
        auto widget = loader.loadWidget(id);
        if (widget) {
            m_container->addWidget(widget);
        }
    }
}

void Panel::changeScreen(QScreen *screen)
{
    disconnect(m_screen, &QScreen::geometryChanged, this, &Panel::onScreenGeometryChanged);
    m_screen = screen;
    connect(m_screen, &QScreen::geometryChanged, this, &Panel::onScreenGeometryChanged);
    m_container->setScreen(m_screen);
    updateGeometry();
}

void Panel::updateGeometry()
{
    QRect rect = refreshRect();
    setGeometry(rect);
    kdk::WindowManager::setGeometry(this, rect);
}

void Panel::initContainer()
{
    m_container = new WidgetContainer("ukui-panel", m_id, this);
    m_container->setOrientation(ContainerProperty::Horizontal);
    m_container->setScreen(m_screen);

    auto item = UkuiPanel::WidgetContainerItem::loadContainerItem(QUrl("qrc:///Container.qml"), m_container);
    item->setParent(rootObject());
    item->setParentItem(rootObject());
}

void Panel::setPosition(Panel::Position position)
{
    if (position == m_position) {
        return;
    }

    m_position = position;
    updateGeometry();

    if (m_container) {
        if (m_position == Left || m_position == Right) {
            m_container->setOrientation(ContainerProperty::Vertical);
        } else {
            m_container->setOrientation(ContainerProperty::Horizontal);
        }
    }
}

} // UkuiPanel
