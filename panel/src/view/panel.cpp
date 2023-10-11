

#include "panel.h"
#include <QUrl>
#include <windowmanager/windowmanager.h>
#include <KWindowSystem>
#include <QPushButton>
#include <QMapIterator>
#include <KWindowEffects>

#include "widget.h"
#include "widget-loader.h"
#include "widget-item.h"
#include "config-loader.h"
#include "widget-container-item.h"

#define DEFAULT_PANEL_SIZE 48
static const QString WIDGETS_KEY = QStringLiteral("widgets");
static const QStringList DEFAULT_LOADING_WIDGETS = {QStringLiteral("org.ukui.menu.starter"),
                                                    QStringLiteral("org.ukui.panel.separator"),
                                                    QStringLiteral("org.ukui.panel.taskManager"),
                                                    QStringLiteral("org.ukui.systemTray"),
                                                    QStringLiteral("org.ukui.panel.calendar"),
                                                    QStringLiteral("org.ukui.panel.showDesktop")
};

namespace UkuiPanel {

Panel::Panel(QScreen *screen, const QString &id, QWindow *parent)
  : UkuiQuick::SharedEngineView(parent),
    m_id(id),
    m_container(new WidgetContainer(QStringLiteral("ukui-panel"), id, this))
{
    setColor(Qt::transparent);
    setResizeMode(UkuiQuick::SharedEngineView::SizeRootObjectToView);
    setFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);

    KWindowSystem::setType(this->winId(), NET::Dock);
    kdk::WindowManager::setOnAllDesktops(this->winId());

    m_config = ConfigLoader::getGlobalConfig(QStringLiteral("panel"), QStringLiteral("ukui-panel"));

    // contents
    setPanelScreen(screen);
    setSource(QStringLiteral("qrc:///main.qml"));
    initContainer();

    // items
    loadContainerItem();
    initWidgets();

//    connect(m_config, &IniConfig::configChanged, this, &Panel::initContainer);
    KWindowEffects::enableBlurBehind(this);

    // test
    auto button = new QPushButton();
    button->resize(200, 100);
    connect(button, &QPushButton::clicked, this, [this] {
        setPosition(UkuiQuick::Position::Pos(m_container->position() - 1));
    });
    button->show();
}

void Panel::setPanelScreen(QScreen *screen)
{
    if (!screen || screen == m_container->screen()) {
        return;
    }

    if (m_container->screen()) {
        m_container->screen()->disconnect(this);
    }

    setScreen(screen);
    m_container->setScreen(screen);
    updateGeometry();
    connect(screen, &QScreen::geometryChanged, this, &Panel::onScreenGeometryChanged);
}

void Panel::onScreenGeometryChanged(const QRect &geometry)
{
    Q_UNUSED(geometry)
    updateGeometry();
}

void Panel::initContainer()
{
    // border, margin
    // [key, default value]
    QMap<QString, int> map;
    map.insert(QStringLiteral("radius"), 0);
    // position的默认值应该为bottom，此处不做处理
    map.insert(QStringLiteral("position"), UkuiQuick::Position::Pos::Left);
    map.insert(QStringLiteral("leftMargin"), 0);
    map.insert(QStringLiteral("topMargin"), 0);
    map.insert(QStringLiteral("rightMargin"), 0);
    map.insert(QStringLiteral("bottomMargin"), 0);
    map.insert(QStringLiteral("leftPadding"), 0);
    map.insert(QStringLiteral("topPadding"), 0);
    map.insert(QStringLiteral("rightPadding"), 0);
    map.insert(QStringLiteral("bottomPadding"), 0);
    map.insert(QStringLiteral("panelSize"), DEFAULT_PANEL_SIZE);

    QStringList keys = map.keys();
    for (const auto &key : keys) {
        QVariant var = m_config->getValue(key);
        if (var.isNull() || var.toInt() < map.value(key)) {
            m_config->setValue(key, map.value(key));
        } else {
            map.insert(key, var.toInt());
        }
    }

    // panelSize
    m_panelSize = map.value(QStringLiteral("panelSize"));

    // container
    m_container->setRadius(map.value(QStringLiteral("radius")));
    m_container->margin()->setLeft(map.value(QStringLiteral("leftMargin")));
    m_container->margin()->setTop(map.value(QStringLiteral("topMargin")));
    m_container->margin()->setRight(map.value(QStringLiteral("rightMargin")));
    m_container->margin()->setBottom(map.value(QStringLiteral("bottomMargin")));
    m_container->padding()->setLeft(map.value(QStringLiteral("leftPadding")));
    m_container->padding()->setTop(map.value(QStringLiteral("topPadding")));
    m_container->padding()->setRight(map.value(QStringLiteral("rightPadding")));
    m_container->padding()->setBottom(map.value(QStringLiteral("bottomPadding")));

    // position
    setPosition(UkuiQuick::Position::Pos(map.value(QStringLiteral("position"))));
}

void Panel::setPosition(UkuiQuick::Position::Pos position)
{
    if (position < UkuiQuick::Position::Pos::Left || position > UkuiQuick::Position::Pos::Bottom) {
        position = UkuiQuick::Position::Pos::Bottom;
    }

    m_container->setPosition(position);
    updateGeometry();

    if (position == UkuiQuick::Position::Left || position == UkuiQuick::Position::Right) {
        m_container->setOrientation(ContainerProperty::Vertical);
    } else {
        m_container->setOrientation(ContainerProperty::Horizontal);
    }

    m_config->setValue("position", position);
}

void Panel::loadContainerItem()
{
    auto item = UkuiPanel::WidgetContainerItem::loadContainerItem(QUrl("qrc:///Container.qml"), m_container);
    item->setParent(rootObject());
    item->setParentItem(rootObject());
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

    WidgetLoader loader;
    for (const auto &id : loadingWidgets) {
        auto widget = loader.loadWidget(id);
        if (widget) {
            m_container->addWidget(widget);
        }
    }
}

void Panel::updateGeometry()
{
    refreshRect();
    setGeometry(m_container->geometry());
    kdk::WindowManager::setGeometry(this, m_container->geometry());
}

void Panel::refreshRect()
{
    int panelSize = m_panelSize;
    // panelRect 为实际占用的区域，包括外边距（margin）
    QRect screenGeometry = m_container->screen()->geometry(), panelRect;
    switch (m_container->position()) {
        default:
        case UkuiQuick::Position::Pos::Bottom:
            panelSize += (m_container->margin()->top() + m_container->margin()->bottom());
            panelRect = screenGeometry.adjusted(0, screenGeometry.height() - panelSize, 0, 0);

            m_container->setGeometry({panelRect.x() + m_container->margin()->left(),
                                      panelRect.y() + m_container->margin()->top(),
                                      panelRect.width() - m_container->margin()->right() - m_container->margin()->left(),
                                      m_panelSize
            });

            KWindowSystem::setExtendedStrut(winId(),
                    /* Left   */  0, 0, 0,
                    /* Right  */  0, 0, 0,
                    /* Top    */  0, 0, 0,
                    /* Bottom */  panelRect.height(), panelRect.left(), panelRect.right()
            );
            break;
        case UkuiQuick::Position::Pos::Left:
            panelSize += (m_container->margin()->left() + m_container->margin()->right());
            panelRect = screenGeometry.adjusted(0, 0, panelSize - screenGeometry.width(), 0);

            m_container->setGeometry({panelRect.x() + m_container->margin()->left(),
                                      panelRect.y() + m_container->margin()->top(),
                                      m_panelSize,
                                      panelRect.height() - m_container->margin()->top() - m_container->margin()->bottom()
            });

            KWindowSystem::setExtendedStrut(winId(),
                    /* Left   */  panelRect.width(), panelRect.top(), panelRect.bottom(),
                    /* Right  */  0, 0, 0,
                    /* Top    */  0, 0, 0,
                    /* Bottom */  0, 0, 0
            );
            break;
        case UkuiQuick::Position::Pos::Top:
            panelSize += (m_container->margin()->top() + m_container->margin()->bottom());
            panelRect = screenGeometry.adjusted(0, 0, 0, panelSize - screenGeometry.height());

            m_container->setGeometry({panelRect.x() + m_container->margin()->left(),
                                      panelRect.y() + m_container->margin()->top(),
                                      panelRect.width() - m_container->margin()->right() - m_container->margin()->left(),
                                      m_panelSize
                                     });

            KWindowSystem::setExtendedStrut(winId(),
                    /* Left   */  0, 0, 0,
                    /* Right  */  0, 0, 0,
                    /* Top    */  panelRect.height(), panelRect.left(), panelRect.right(),
                    /* Bottom */  0, 0, 0
            );
            break;
        case UkuiQuick::Position::Pos::Right:
            panelSize += (m_container->margin()->left() + m_container->margin()->right());
            panelRect =  screenGeometry.adjusted(screenGeometry.width() - panelSize, 0, 0, 0);

            m_container->setGeometry({panelRect.x() + m_container->margin()->left(),
                                      panelRect.y() + m_container->margin()->top(),
                                      m_panelSize,
                                      panelRect.height() - m_container->margin()->top() - m_container->margin()->bottom()
                                     });

            KWindowSystem::setExtendedStrut(winId(),
                    /* Left   */  0, 0, 0,
                    /* Right  */  panelRect.width(), panelRect.top(), panelRect.bottom(),
                    /* Top    */  0, 0, 0,
                    /* Bottom */  0, 0, 0
            );
            break;
    }
}

} // UkuiPanel
