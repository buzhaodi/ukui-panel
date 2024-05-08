

#include "panel.h"
#include <QUrl>
#include <windowmanager/windowmanager.h>
#include <KWindowSystem>
#include <QMapIterator>
#include <KWindowEffects>
#include <utility>
#include <QMenu>
#include <QCursor>
#include <QGuiApplication>
#include <QGSettings>

#include <widget.h>
#include <widget-item.h>
#include <config-loader.h>
#include <app-launcher.h>
#include "general-config-define.h"
#include "widget-model.h"

#define DEFAULT_PANEL_SIZE 48
static const QString WIDGETS_KEY = QStringLiteral("widgets");
static const QString AUTO_HIDE_KEY = QStringLiteral("panelAutoHide");
static const QStringList DEFAULT_LOADING_WIDGETS = {QStringLiteral("org.ukui.menu.starter"),
                                                    QStringLiteral("org.ukui.panel.search"),
                                                    QStringLiteral("org.ukui.panel.taskView"),
                                                    QStringLiteral("org.ukui.panel.separator"),
                                                    QStringLiteral("org.ukui.panel.taskManager"),
                                                    QStringLiteral("org.ukui.systemTray"),
                                                    QStringLiteral("org.ukui.panel.calendar"),
                                                    QStringLiteral("org.ukui.panel.showDesktop")
};
static const int MASK_SIZE = 4;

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
        : UkuiQuick::WidgetContainerView(parent),
          m_id(id),
          m_container(new UkuiQuick::WidgetContainer(QStringLiteral("ukui-panel"), id, this))
{
    qRegisterMetaType<QList<int>>();
    qmlRegisterType<UkuiPanel::WidgetSortModel>("org.ukui.panel.impl", 1, 0, "WidgetSortModel");
    setContainer(m_container);

    m_windowProxy = new UkuiQuick::WindowProxy(this, UkuiQuick::WindowProxy::Operation::SkipTaskBar |
                                                     UkuiQuick::WindowProxy::Operation::SkipSwitcher);
    m_hideTimer = new QTimer(this);
    m_hideTimer->setSingleShot(true);
    m_hideTimer->setInterval(500);
    connect(m_hideTimer, &QTimer::timeout, this, &Panel::performHide);

    m_config = UkuiQuick::ConfigLoader::getGlobalConfig(QStringLiteral("panel"), QStringLiteral("ukui-panel"));
    QVariant value = m_config->getValue(QStringLiteral("lockPanel"));
    if (!value.isValid()) {
        value = false;
        m_config->setValue(QStringLiteral("lockPanel"), value);
    }
    setLockPanel(value.toBool(), true);

    value = m_config->getValue(AUTO_HIDE_KEY);
    if (!value.isValid()) {
        value = false;
        m_config->setValue(AUTO_HIDE_KEY, value);
    }
    m_autoHide = value.toBool();

    QTimer::singleShot(0, this, [&](){
        if (m_autoHide) {
            if (performHide()) {
                return;
            }
        }
        m_windowProxy->setPanelBehavior(UkuiQuick::WindowProxy::PanelBehavior::AlwaysVisible);
        show();
        updateMask();
    });

    setColor(Qt::transparent);
    setFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    m_windowProxy->setWindowType(UkuiQuick::WindowType::Dock);
    KWindowEffects::enableBlurBehind(this);
    rootContext()->setContextProperty("panel", this);

    // contents
    setPanelScreen(screen);
    initContainer();
    loadWidgetsConfig();
    loadContainerItem();
    initWidgets();
    loadActions();

    connect(m_config, &UkuiQuick::IniConfig::configChanged, this, [this](const QString &key) {
        if (key == QStringLiteral("position")) {
            setPosition(UkuiQuick::Types::Pos(m_config->getValue(key).toInt()));
        } else if (key == QStringLiteral("panelSize")) {
            auto panelSize = m_config->getValue(key).value<int>();
            setPanelSize(panelSize);
        } else if (key == QStringLiteral("panelSizePolicy")) {
            auto policy = m_config->getValue(key).value<GeneralConfigDefine::PanelSizePolicy>();
            setPanelPolicy(policy);
        } else if (key == AUTO_HIDE_KEY) {
            setAutoHide(m_config->getValue(AUTO_HIDE_KEY).toBool());
        } else if (key == QStringLiteral("lockPanel")) {
            setLockPanel(m_config->getValue(key).toBool());
        }
        if (key == QStringLiteral("disabledWidgets")) {
            QStringList disabledWidgets = m_config->getValue(key).toStringList();
            if (disabledWidgets == m_disabledWidgets) {
                return;
            }

            QStringList tmp;
            tmp.append(disabledWidgets);
            tmp.append(m_disabledWidgets);

            QSet<QString> set;
            for (const auto &item: tmp) {
                set << item;
            }

            for (const auto &item: set) {
                disableWidget(item, disabledWidgets.contains(item));
            }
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
    list.append({QStringLiteral("radius"), 0, 0, 24});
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
    for (const auto &item: list) {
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
    m_container->setHost(UkuiQuick::WidgetMetadata::Host::Panel);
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
    connect(m_container, &UkuiQuick::WidgetContainer::activeChanged, this, &Panel::onContainerActiveChanged);
}

void Panel::setPosition(UkuiQuick::Types::Pos position)
{
    if (position != m_container->position()) {
        // 任务栏位置与屏幕：上: 1, 下: 0, 左: 2, 右: 3, 如果为其他值，则说明任务栏不存在
        int panelPosition = 0;
        switch (position) {
            case UkuiQuick::Types::Left:
                panelPosition = 2;
                break;
            case UkuiQuick::Types::Top:
                panelPosition = 1;
                break;
            case UkuiQuick::Types::Right:
                panelPosition = 3;
                break;
            default:
            case UkuiQuick::Types::Bottom:
                panelPosition = 0;
                position = UkuiQuick::Types::Pos::Bottom;
                break;
        }

        m_container->setPosition(position);
        updateGeometry();

        if (position == UkuiQuick::Types::Left || position == UkuiQuick::Types::Right) {
            m_container->setOrientation(UkuiQuick::Types::Vertical);
        } else {
            m_container->setOrientation(UkuiQuick::Types::Horizontal);
        }

        m_config->setValue(QStringLiteral("position"), position);
        // 仅同步到gsetting
        QGSettings settings("org.ukui.panel.settings", "/org/ukui/panel/settings/", this);
        settings.set(QStringLiteral("panelposition"), panelPosition);
    }

    if (m_positionAction) {
        updatePositionAction();
    }
}

void Panel::setPanelSize(int size)
{
    if (size == m_panelSize) {
        return;
    }

    if (size < DEFAULT_PANEL_SIZE) {
        size = DEFAULT_PANEL_SIZE;
    } else if (size > 92) {
        size = 92;
    }

    m_panelSize = size;
    updateGeometry();
    m_config->setValue(QStringLiteral("panelSize"), m_panelSize);
    // 仅同步到gsetting
    QGSettings settings("org.ukui.panel.settings", "/org/ukui/panel/settings/", this);
    settings.set(QStringLiteral("panelsize"), m_panelSize);
}

void Panel::loadContainerItem()
{
    setSource(QUrl("qrc:///Container.qml"));
}

void Panel::loadWidgetsConfig()
{
    QVariant widgets = m_config->getValue(QStringLiteral("widgets"));
    QStringList widgetList, widgetsOrder;

    if (widgets.isNull()) {
        for (const auto &widget: DEFAULT_LOADING_WIDGETS) {
            int instanceId = widgetList.size();
            widgetsOrder.append(QString::number(instanceId));
            widgetList.append(widget + QStringLiteral(":") + widgetsOrder.last());

            m_widgetMap.insert(instanceId, widget);
            m_widgetsOrder.append(instanceId);
        }

        m_config->setValue(QStringLiteral("widgets"), widgetList);
        m_config->setValue(QStringLiteral("widgetsOrder"), widgetsOrder);

    } else {
        widgetList = widgets.toStringList();
        widgetsOrder = m_config->getValue(QStringLiteral("widgetsOrder")).toStringList();

        bool ok = false;
        for (const auto &item: widgetList) {
            QStringList tmp = item.split(QStringLiteral(":"));
            if (tmp.size() != 2) {
                continue;
            }

            int instanceId = tmp.last().toInt(&ok);
            if (ok) {
                m_widgetMap.insert(instanceId, tmp.first());
                if (!widgetsOrder.contains(tmp.last())) {
                    widgetsOrder << tmp.last();
                }
            }
        }

        for (const auto &item: widgetsOrder) {
            int instanceId = item.toInt(&ok);
            if (ok) {
                m_widgetsOrder << instanceId;
            }
        }

        m_config->setValue(QStringLiteral("widgetsOrder"), widgetsOrder);
    }

    // 禁用列表
    m_disabledWidgets = m_config->getValue(QStringLiteral("disabledWidgets")).toStringList();

    // widgetsOrder
    rootContext()->setContextProperty("widgetsOrder", QVariant::fromValue(m_widgetsOrder));
}

void Panel::initWidgets()
{
    // 加载Widget
    QMapIterator<int, QString> iterator(m_widgetMap);
    while (iterator.hasNext()) {
        iterator.next();
        if (m_disabledWidgets.contains(iterator.value())) {
            continue;
        }

        m_container->addWidget(iterator.value(), iterator.key());
    }


    // 卸载插件选项
    QStringList canRemove;
//    canRemove << QStringLiteral("org.ukui.panel.search");
    canRemove << QStringLiteral("org.ukui.panel.taskView");

    QStringList widgets = m_widgetMap.values();
    widgets.removeDuplicates();
    for (const auto &wid: widgets) {
        if (canRemove.contains(wid)) {
            UkuiQuick::WidgetMetadata metadata = UkuiQuick::WidgetContainer::widgetLoader().loadMetadata(wid);
            if (!metadata.isValid()) {
                continue;
            }

            auto action = new QAction(metadata.name());
            action->setProperty("widget", wid);
            action->setCheckable(true);
            action->setChecked(!m_disabledWidgets.contains(wid));

            m_widgetActions << action;
            connect(action, &QAction::triggered, this, [this, action] {
                widgetActionTriggered(action);
            });
        }
    }
}

void Panel::updateGeometry()
{
    refreshRect();

    if(m_container->geometry().width() == 0 || m_container->geometry().height() == 0) {
        return;
    }
    m_windowProxy->setGeometry(m_container->geometry());
    updateMask();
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
                                      panelRect.width() - m_container->margin()->right() -
                                      m_container->margin()->left(),
                                      m_panelSize
                                     });
            if (!m_autoHide) {
                KWindowSystem::setExtendedStrut(winId(),
                        /* Left   */  0, 0, 0,
                        /* Right  */  0, 0, 0,
                        /* Top    */  0, 0, 0,
                        /* Bottom */  panelRect.height(), panelRect.left(), panelRect.right()
                );
            }

            m_windowProxy->slideWindow(this, UkuiQuick::WindowProxy::SlideFromLocation::BottomEdge);
            break;
        case UkuiQuick::Types::Pos::Left:
            panelSize += (m_container->margin()->left() + m_container->margin()->right());
            panelRect = screenGeometry.adjusted(0, 0, panelSize - screenGeometry.width(), 0);

            m_container->setGeometry({panelRect.x() + m_container->margin()->left(),
                                      panelRect.y() + m_container->margin()->top(),
                                      m_panelSize,
                                      panelRect.height() - m_container->margin()->top() -
                                      m_container->margin()->bottom()
                                     });
            if (!m_autoHide) {
                KWindowSystem::setExtendedStrut(winId(),
                        /* Left   */  panelRect.width(), panelRect.top(), panelRect.bottom(),
                        /* Right  */  0, 0, 0,
                        /* Top    */  0, 0, 0,
                        /* Bottom */  0, 0, 0
                );
            }
            m_windowProxy->slideWindow(this, UkuiQuick::WindowProxy::SlideFromLocation::LeftEdge);
            break;
        case UkuiQuick::Types::Pos::Top:
            panelSize += (m_container->margin()->top() + m_container->margin()->bottom());
            panelRect = screenGeometry.adjusted(0, 0, 0, panelSize - screenGeometry.height());

            m_container->setGeometry({panelRect.x() + m_container->margin()->left(),
                                      panelRect.y() + m_container->margin()->top(),
                                      panelRect.width() - m_container->margin()->right() -
                                      m_container->margin()->left(),
                                      m_panelSize
                                     });
            if (!m_autoHide) {
                KWindowSystem::setExtendedStrut(winId(),
                        /* Left   */  0, 0, 0,
                        /* Right  */  0, 0, 0,
                        /* Top    */  panelRect.height(), panelRect.left(), panelRect.right(),
                        /* Bottom */  0, 0, 0
                );
            }

            m_windowProxy->slideWindow(this, UkuiQuick::WindowProxy::SlideFromLocation::TopEdge);
            break;
        case UkuiQuick::Types::Pos::Right:
            panelSize += (m_container->margin()->left() + m_container->margin()->right());
            panelRect = screenGeometry.adjusted(screenGeometry.width() - panelSize, 0, 0, 0);

            m_container->setGeometry({panelRect.x() + m_container->margin()->left(),
                                      panelRect.y() + m_container->margin()->top(),
                                      m_panelSize,
                                      panelRect.height() - m_container->margin()->top() -
                                      m_container->margin()->bottom()
                                     });
            if (!m_autoHide) {
                KWindowSystem::setExtendedStrut(winId(),
                        /* Left   */  0, 0, 0,
                        /* Right  */  panelRect.width(), panelRect.top(), panelRect.bottom(),
                        /* Top    */  0, 0, 0,
                        /* Bottom */  0, 0, 0
                );
            }

            m_windowProxy->slideWindow(this, UkuiQuick::WindowProxy::SlideFromLocation::RightEdge);
            break;
    }
}

void Panel::setPanelPolicy(GeneralConfigDefine::PanelSizePolicy sizePolicy)
{
    if (sizePolicy != m_sizePolicy) {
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
        emit enableCustomSizeChanged();
    }

    if (m_sizeAction) {
        updateSizeAction();
    }
}

void Panel::widgetActionTriggered(const QAction *action)
{
    QString id = action->property("widget").toString();
    if (id.isEmpty()) {
        return;
    }

    disableWidget(id, !action->isChecked());
    m_config->setValue(QStringLiteral("disabledWidgets"), m_disabledWidgets);
}

void Panel::disableWidget(const QString &id, bool disable)
{
    if (disable) {
        // 禁用
        if (m_disabledWidgets.contains(id)) {
            return;
        }
        m_disabledWidgets.append(id);

        // 卸载全部widget
        QVector<UkuiQuick::Widget *> widgets = m_container->widgets();
        for (const auto &item: widgets) {
            if (item->id() == id) {
                m_container->removeWidget(item);
            }
        }
    } else {
        // 启用
        if (m_disabledWidgets.removeAll(id) == 0) {
            return;
        }

        // 重新激活全部widget
        QMapIterator<int, QString> iterator(m_widgetMap);
        while (iterator.hasNext()) {
            iterator.next();
            if (iterator.value() == id) {
                container()->addWidget(iterator.value(), iterator.key());
            }
        }
    }

    for (const auto &action: m_widgetActions) {
        if (action->property("widget").toString() == id) {
            action->setChecked(!disable);
            break;
        }
    }
}

void Panel::loadActions()
{
    QList<QAction *> actions;
    // widget操作
    actions << m_widgetActions;

    // 分割线
    auto *separator = new QAction(this);
    separator->setSeparator(true);
    actions << separator;

    auto showDesktop = new QAction(tr("Show Desktop"), this);
    connect(showDesktop, &QAction::triggered, this, [] {
        KWindowSystem::setShowingDesktop(!KWindowSystem::showingDesktop());
    });
    actions << showDesktop;

    auto systemMonitor = new QAction(tr("System Monitor"), this);
    connect(systemMonitor, &QAction::triggered, this, [] {
        UkuiQuick::AppLauncher::instance()->launchApp(QStringLiteral("/usr/share/applications/ukui-system-monitor.desktop"));
    });
    actions << systemMonitor;

    // 分割线
    auto *separator2 = new QAction(this);
    separator2->setSeparator(true);
    actions << separator2;

    // actions
    initSizeAction();
    initPositionAction();

    // 调整大小
    actions << m_sizeAction;
    // 调整位置
    actions << m_positionAction;
    actions << m_lockPanelAction;

    // 自动隐藏
    m_autoHideAction = new QAction(tr("Auto Hide"), this);
    m_autoHideAction->setCheckable(true);
    m_autoHideAction->setChecked(m_autoHide);
    connect(m_autoHideAction, &QAction::triggered, this, [this] {
        setAutoHide(m_autoHideAction->isChecked());
    });

    actions << m_autoHideAction;

    auto panelSetting = new QAction(tr("Panel Setting"), this);
    connect(panelSetting, &QAction::triggered, this, [] {
        UkuiQuick::AppLauncher::instance()->launchAppWithArguments(QStringLiteral("/usr/share/applications/ukui-control-center.desktop"), {"-m", "Panel"});
    });
    actions << panelSetting;

    m_container->setActions(actions);
}

void Panel::initSizeAction()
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

    connect(sizeAction->menu(), &QMenu::triggered, this, [this](QAction *action) {
        auto sizePolicy = action->property("sizePolicy").value<GeneralConfigDefine::PanelSizePolicy>();
        setPanelPolicy(sizePolicy);
    });

    m_sizeAction = sizeAction;
    updateSizeAction();
}

void Panel::updateSizeAction()
{
    for (const auto &action: m_sizeAction->menu()->actions()) {
        action->setCheckable(true);
        auto sp = action->property("sizePolicy").value<GeneralConfigDefine::PanelSizePolicy>();
        action->setChecked(sp == m_sizePolicy);
    }
}

void Panel::initPositionAction()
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

    connect(positionAction->menu(), &QMenu::triggered, this, [this](QAction *action) {
        auto pos = action->property("position").value<UkuiQuick::Types::Pos>();
        setPosition(pos);
    });

    m_positionAction = positionAction;

    m_lockPanelAction = new QAction(tr("Lock Panel"), this);
    m_lockPanelAction->setCheckable(true);
    m_lockPanelAction->setChecked(m_lockPanel);
    connect(m_lockPanelAction, &QAction::triggered, this, [this] {
        setLockPanel(m_lockPanelAction->isChecked());
    });

    updatePositionAction();
}

void Panel::updatePositionAction()
{
    for (const auto &action: m_positionAction->menu()->actions()) {
        action->setCheckable(true);
        action->setChecked(action->property("position").value<UkuiQuick::Types::Pos>() == m_container->position());
    }

    m_lockPanelAction->setChecked(m_lockPanel);
    m_positionAction->setEnabled(!m_lockPanel);
}

void Panel::setAutoHide(bool autoHide)
{
    if (m_autoHide == autoHide) {
        return;
    }

    m_autoHide = autoHide;
    if (m_autoHide) {
        KWindowSystem::setExtendedStrut(winId(),
                                        0, 0, 0,
                                        0, 0, 0,
                                        0, 0, 0,
                                        0, 0, 0
        );
        performHide();
    } else {
        refreshRect();
        performShow();
    }

    if (m_autoHideAction) {
        m_autoHideAction->setChecked(m_autoHide);
    }

    m_config->setValue(AUTO_HIDE_KEY, m_autoHide);
    QGSettings settings("org.ukui.panel.settings", "/org/ukui/panel/settings/", this);
    settings.set(QStringLiteral("hidepanel"), m_autoHide);
}

bool Panel::event(QEvent *e)
{
    switch (e->type()) {
        case QEvent::Leave: {
            if (m_autoHide && !m_isHidden) {
                m_hideTimer->start();
            }
            return QQuickWindow::event(e);
        }
        case QEvent::Enter: {
            if (m_autoHide) {
                if (m_hideTimer->isActive()) {
                    m_hideTimer->stop();
                }
                if (m_isHidden) {
                    performShow();
                }
            }
        }
        default:
            return QQuickWindow::event(e);

    }
}

bool Panel::performHide()
{
    if (m_autoHide && !m_container->active()) {
        if (UkuiQuick::WindowProxy::isWayland()) {
            m_windowProxy->setPanelBehavior(UkuiQuick::WindowProxy::PanelBehavior::WindowsGoBelow);
        }
        hide();
        KWindowEffects::enableBlurBehind(this, false);
        this->rootItem()->setVisible(false);
        m_isHidden = true;
        updateMask();
        show();
        return true;
    }
    return false;
}

void Panel::performShow()
{
    if (m_isHidden || !m_autoHide) {
        if (UkuiQuick::WindowProxy::isWayland() && !m_autoHide) {
            m_windowProxy->setPanelBehavior(UkuiQuick::WindowProxy::PanelBehavior::AlwaysVisible);
        }
        hide();
        KWindowEffects::enableBlurBehind(this);
        this->rootItem()->setVisible(true);
        setMask(QRegion(0, 0, geometry().width(), geometry().height()));
    }
    show();
    m_isHidden = false;
    updateMask();
}

void Panel::customPanelSize(bool isAdd)
{
    if (m_sizePolicy == GeneralConfigDefine::Custom) {
        setPanelSize(isAdd ? m_panelSize + 1 : m_panelSize - 1);
    }
}

void Panel::changeCursor(const QString &type)
{
    if (type.isEmpty()) {
        QGuiApplication::restoreOverrideCursor();
        return;
    }

    Qt::CursorShape shape = Qt::CustomCursor;
    if (type == "resizeVec") {
        shape = Qt::SizeVerCursor;
    } else if (type == "resizeHor") {
        shape = Qt::SizeHorCursor;
    } else if (type == "move") {
        shape = Qt::SizeAllCursor;
    }

    if (shape == Qt::CustomCursor) {
        QGuiApplication::restoreOverrideCursor();
        return;
    }

    auto cursor = QGuiApplication::overrideCursor();
    if (cursor && cursor->shape() == shape) {
        return;
    }

    QGuiApplication::setOverrideCursor({shape});
}

bool Panel::enableCustomSize() const
{
    return m_sizePolicy == GeneralConfigDefine::Custom;
}

void Panel::changePanelPos(UkuiQuick::Types::Pos pos)
{
    setPosition(pos);
}

void Panel::setLockPanel(bool locked, bool noEmit)
{
    if (locked == m_lockPanel) {
        return;
    }

    m_lockPanel = locked;
    if (!noEmit) {
        updatePositionAction();
        emit lockPanelChanged();
    }

    m_config->setValue(QStringLiteral("lockPanel"), m_lockPanel);
    QGSettings settings("org.ukui.panel.settings", "/org/ukui/panel/settings/", this);
    settings.set(QStringLiteral("lockpanel"), m_lockPanel);
}

bool Panel::lockPanel() const
{
    return m_lockPanel;
}

void Panel::onContainerActiveChanged()
{
    if (m_container->active()) {
        if (m_isHidden) {
            performShow();
        }
    } else {
        if (m_autoHide && !geometry().contains(QCursor::pos())) {
            m_hideTimer->start();
        }
    }
}

void Panel::updateMask()
{
    QRegion mask;
    if (m_isHidden) {
        switch (m_container->position()) {
            case UkuiQuick::Types::Left:
                mask = QRegion(0, 0, MASK_SIZE, geometry().height());
                break;
            case UkuiQuick::Types::Top:
                mask = QRegion(0, 0, geometry().width(), MASK_SIZE);
                break;
            case UkuiQuick::Types::Right:
                mask = QRegion(geometry().width() - MASK_SIZE, 0, MASK_SIZE, geometry().height());
                break;
            case UkuiQuick::Types::Bottom:
                mask = QRegion(0, geometry().height() - MASK_SIZE, geometry().width(), MASK_SIZE);
                break;
            default:
                break;
        }
    } else {
        mask = QRegion();
    }
    setMask(mask);
}

} // UkuiPanel
