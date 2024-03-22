

#include "panel.h"
#include <QUrl>
#include <windowmanager/windowmanager.h>
#include <KWindowSystem>
#include <QMapIterator>
#include <KWindowEffects>
#include <utility>
#include <QMenu>

#include <widget.h>
#include <widget-loader.h>
#include <widget-item.h>
#include <config-loader.h>
#include <widget-container-item.h>
#include "general-config-define.h"

#define DEFAULT_PANEL_SIZE 48
static const QString WIDGETS_KEY = QStringLiteral("widgets");
static const QStringList DEFAULT_LOADING_WIDGETS = {QStringLiteral("org.ukui.menu.starter"),
                                                    QStringLiteral("org.ukui.panel.search"),
                                                    QStringLiteral("org.ukui.panel.taskView"),
                                                    QStringLiteral("org.ukui.panel.separator"),
                                                    QStringLiteral("org.ukui.panel.taskManager"),
                                                    QStringLiteral("org.ukui.systemTray"),
                                                    QStringLiteral("org.ukui.panel.calendar"),
                                                    QStringLiteral("org.ukui.panel.showDesktop")
};

namespace UkuiPanel {

class NumberSetting
{
public:
    NumberSetting(QString k, int d, int l, int r) : key(std::move(k)), defaultValue(d), min(l), max(r) {}

    QString key;
    int defaultValue {0};
    int min {0};
    int max {0};
};

Panel::Panel(Screen *screen, const QString &id, QWindow *parent)
  : UkuiQuick::SharedEngineView(parent),
    m_id(id),
    m_container(new UkuiQuick::WidgetContainer(QStringLiteral("ukui-panel"), id, this))
{
    setColor(Qt::transparent);
    setResizeMode(UkuiQuick::SharedEngineView::SizeRootObjectToView);
    setFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);

    KWindowSystem::setType(this->winId(), NET::Dock);
    kdk::WindowManager::setOnAllDesktops(this->winId());

    m_config = UkuiQuick::ConfigLoader::getGlobalConfig(QStringLiteral("panel"), QStringLiteral("ukui-panel"));

    // contents
    setPanelScreen(screen);
    setSource(QStringLiteral("qrc:///main.qml"));
    initContainer();

    // items
    loadContainerItem();
    initWidgets();

    KWindowEffects::enableBlurBehind(this);
    kdk::WindowManager::setSkipSwitcher(this, true);
    kdk::WindowManager::setSkipTaskBar(this, true);

    connect(m_config, &UkuiQuick::IniConfig::configChanged, this, [this] (const QString &key) {
        if (key == QStringLiteral("position")) {
            setPosition(UkuiQuick::Types::Pos(m_config->getValue(key).toInt()));
        } else if (key == QStringLiteral("panelSize")) {
            auto panelSize = m_config->getValue(key).value<int>();
            setPanelSize(panelSize);
        } else if (key == QStringLiteral("panelSizePolicy")) {
            auto policy = m_config->getValue(key).value<GeneralConfigDefine::PanelSizePolicy>();
            setPanelPolicy(policy);
        }
    });
}

void Panel::setPanelScreen(Screen *screen)
{
    if (!screen || screen->internal() == m_container->screen()) {
        return;
    }

    if (m_container->screen()) {
        m_container->screen()->disconnect(this);
    }

    setScreen(screen->internal());
    m_container->setScreen(screen->internal());
    updateGeometry();
    connect(screen, &Screen::geometryChanged, this, &Panel::onScreenGeometryChanged);
}

void Panel::onScreenGeometryChanged(const QRect &geometry)
{
    Q_UNUSED(geometry)
    updateGeometry();
}

void Panel::initContainer()
{
    // border, margin
    QList<NumberSetting> list;
    list.append({QStringLiteral("radius"),0, 0, 24});
    list.append({QStringLiteral("leftMargin"), 0, 0, 512});
    list.append({QStringLiteral("topMargin"), 0, 0, 512});
    list.append({QStringLiteral("rightMargin"), 0, 0, 512});
    list.append({QStringLiteral("bottomMargin"), 0, 0, 512});
    list.append({QStringLiteral("leftPadding"), 2, 0, 48});
    list.append({QStringLiteral("topPadding"), 2, 0, 48});
    list.append({QStringLiteral("rightPadding"), 2, 0, 48});
    list.append({QStringLiteral("bottomPadding"), 2, 0, 48});
    list.append({QStringLiteral("panelSize"), DEFAULT_PANEL_SIZE, DEFAULT_PANEL_SIZE, 128});
    list.append({QStringLiteral("position"), UkuiQuick::Types::Pos::Bottom, UkuiQuick::Types::Pos::Left, UkuiQuick::Types::Pos::Bottom});
    list.append({QStringLiteral("panelSizePolicy"), GeneralConfigDefine::Small, GeneralConfigDefine::Small, GeneralConfigDefine::Custom});

    QMap<QString, int> map;
    for (const auto &item : list) {
        QVariant var = m_config->getValue(item.key);
        int v = var.toInt();
        if (var.isNull() || (v < item.min || v > item.max)) {
            v = item.defaultValue;
            m_config->setValue(item.key, item.defaultValue);
        }

        map.insert(item.key, v);
    }

    // panelSize
    m_panelSize = map.value(QStringLiteral("panelSize"));
    setPanelPolicy(static_cast<GeneralConfigDefine::PanelSizePolicy>(map.value(QStringLiteral("panelSizePolicy"))));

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
    setPosition(UkuiQuick::Types::Pos(map.value(QStringLiteral("position"))));

    loadActions();
}

void Panel::setPosition(UkuiQuick::Types::Pos position)
{
    if (position == m_container->position()) {
        return;
    }

    if (position < UkuiQuick::Types::Pos::Left || position > UkuiQuick::Types::Pos::Bottom) {
        position = UkuiQuick::Types::Pos::Bottom;
    }

    m_container->setPosition(position);
    updateGeometry();

    if (position == UkuiQuick::Types::Left || position == UkuiQuick::Types::Right) {
        m_container->setOrientation(UkuiQuick::Types::Vertical);
    } else {
        m_container->setOrientation(UkuiQuick::Types::Horizontal);
    }

    m_config->setValue(QStringLiteral("position"), position);
}

void Panel::setPanelSize(int size)
{
    if (size == m_panelSize) {
        return;
    }

    if (size < DEFAULT_PANEL_SIZE) {
        size = DEFAULT_PANEL_SIZE;
    } else if (size > 128) {
        size = 128;
    }

    m_panelSize = size;
    updateGeometry();
    m_config->setValue(QStringLiteral("panelSize"), m_panelSize);
}

void Panel::loadContainerItem()
{
    auto item = UkuiQuick::WidgetContainerItem::loadContainerItem(QUrl("qrc:///Container.qml"), m_container);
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

    UkuiQuick::WidgetLoader loader;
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
        case UkuiQuick::Types::Pos::Bottom:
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
        case UkuiQuick::Types::Pos::Left:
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
        case UkuiQuick::Types::Pos::Top:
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
        case UkuiQuick::Types::Pos::Right:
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

void Panel::loadActions()
{
    QList<QAction *> actions;

//    auto *separator = new QAction(this);
//    separator->setSeparator(true);
//    actions << separator;

    // 调整大小
    actions << sizeAction();
    // 调整位置
    actions << positionAction();

    m_container->setActions(actions);
}

void Panel::setPanelPolicy(GeneralConfigDefine::PanelSizePolicy sizePolicy)
{
    if (sizePolicy == m_sizePolicy) {
        return;
    }

    switch (sizePolicy) {
        default:
        case GeneralConfigDefine::Small:
            m_sizePolicy = GeneralConfigDefine::Small;
            setPanelSize(48);
            break;
        case GeneralConfigDefine::Medium:
            m_sizePolicy = GeneralConfigDefine::Medium;
            setPanelSize(72);
            break;
        case GeneralConfigDefine::Large:
            m_sizePolicy = GeneralConfigDefine::Large;
            setPanelSize(92);
            break;
        case GeneralConfigDefine::Custom:
            m_sizePolicy = GeneralConfigDefine::Custom;
            break;
    }

    m_config->setValue(QStringLiteral("panelSizePolicy"), m_sizePolicy);
}

QAction *Panel::sizeAction()
{
    auto *sizeAction = new QAction(tr("Panel Size"), this);
    sizeAction->setMenu(new QMenu());

    QAction *action = sizeAction->menu()->addAction(tr("Large"));
    action->setProperty("sizePolicy", GeneralConfigDefine::Large);

    action = sizeAction->menu()->addAction(tr("Medium"));
    action->setProperty("sizePolicy", GeneralConfigDefine::Medium);

    action = sizeAction->menu()->addAction(tr("Small"));
    action->setProperty("sizePolicy", GeneralConfigDefine::Small);

    action = sizeAction->menu()->addAction(tr("Custom"));
    action->setProperty("sizePolicy", GeneralConfigDefine::Custom);

    for (const auto &item : sizeAction->menu()->actions()) {
        item->setCheckable(true);
        item->setChecked(item->property("sizePolicy").value<GeneralConfigDefine::PanelSizePolicy>() == m_sizePolicy);
    }

    connect(sizeAction->menu(), &QMenu::triggered, this, [this, sizeAction] (QAction *action) {
        auto sizePolicy = action->property("sizePolicy").value<GeneralConfigDefine::PanelSizePolicy>();
        setPanelPolicy(sizePolicy);

        for (const auto &act : sizeAction->menu()->actions()) {
            auto sp = act->property("sizePolicy").value<GeneralConfigDefine::PanelSizePolicy>();
            act->setChecked(sp == m_sizePolicy);
        }
    });
    
    return sizeAction;
}

QAction *Panel::positionAction()
{
    auto *positionAction = new QAction(tr("Panel Position"), this);
    positionAction->setMenu(new QMenu());

    QAction *action = positionAction->menu()->addAction(tr("Top"));
    action->setProperty("position", UkuiQuick::Types::Top);

    action = positionAction->menu()->addAction(tr("Bottom"));
    action->setProperty("position", UkuiQuick::Types::Bottom);

    action = positionAction->menu()->addAction(tr("Left"));
    action->setProperty("position", UkuiQuick::Types::Left);

    action = positionAction->menu()->addAction(tr("Right"));
    action->setProperty("position", UkuiQuick::Types::Right);

    for (const auto &item : positionAction->menu()->actions()) {
        item->setCheckable(true);
        item->setChecked(item->property("position").value<UkuiQuick::Types::Pos>() == m_container->position());
    }

    connect(positionAction->menu(), &QMenu::triggered, this, [this, positionAction] (QAction *action) {
        auto pos = action->property("position").value<UkuiQuick::Types::Pos>();
        setPosition(pos);
        for (const auto &act : positionAction->menu()->actions()) {
            auto actPos = act->property("position").value<UkuiQuick::Types::Pos>();
            act->setChecked(actPos == m_container->position());
        }
    });

    return positionAction;
}

} // UkuiPanel
