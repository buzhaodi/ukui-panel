#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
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


#include "ukuipanel.h"
#include "common/common.h"
#include "iukuipanelplugin.h"
#include "ukuipanelapplication.h"
#include "ukuipanellayout.h"
#include "statusbarwidgets.h"
#include "workspacewallpaper.h"
#include "plugin.h"
#include "panelpluginsmodel.h"
#include "windownotifier.h"
#include "common/ukuiplugininfo.h"

#include <QScreen>
#include <QWindow>
#include <QtX11Extras/QX11Info>
#include <QDebug>
#include <QString>
#include <QDesktopWidget>
#include <QMenu>
#include <QActionGroup>
#include <QPushButton>
#include <functional>
#include <KWayland/Client/surface.h>
#include <KWayland/Client/plasmashell.h>
#include <QMessageBox>
#include <QDropEvent>
#include <XdgIcon>
#include <XdgDirs>
#include <QPainter>
#include <QPainterPath>
#include <QScrollArea>
#include <KWindowEffects>
#include <QMetaEnum>
#include <QtDBus>

#include <KWindowSystem/KWindowSystem>
#include <KWindowSystem/NETWM>
#include <KF5/KScreen/kscreen/output.h>
#include <KF5/KScreen/kscreen/configmonitor.h>

#include <QGSettings>
// Turn on this to show the time required to load each plugin during startup
// #define DEBUG_PLUGIN_LOADTIME

#include "common_fun/ukuipanel_infomation.h"
#include "common_fun/dbus-adaptor.h"
#include "common_fun/panel_commission.h"
#include "windowmanager/windowmanager.h"

/************************************************
 Returns the Position by the string.
 String is one of "Top", "Left", "Bottom", "Right", string is not case sensitive.
 If the string is not correct, returns defaultValue.
 ************************************************/
IUKUIPanel::Position UKUIPanel::strToPosition(const QString& str, IUKUIPanel::Position defaultValue)
{
    if (str.toUpper() == "TOP")    return UKUIPanel::PositionTop;
    if (str.toUpper() == "LEFT")   return UKUIPanel::PositionLeft;
    if (str.toUpper() == "RIGHT")  return UKUIPanel::PositionRight;
    if (str.toUpper() == "BOTTOM") return UKUIPanel::PositionBottom;
    return defaultValue;
}

IUKUIPanel::Position UKUIPanel::intToPosition(const int position, IUKUIPanel::Position defaultValue)
{
    if (position == 1)    return UKUIPanel::PositionTop;
    if (position == 2)   return UKUIPanel::PositionLeft;
    if (position == 3)  return UKUIPanel::PositionRight;
    if (position == 0) return UKUIPanel::PositionBottom;
    return defaultValue;
}

/************************************************
 Return  string representation of the position
 *******************************************connect(QApplication::desktop(), &QDesktopWidget::resized, this, &UKUIPanel::ensureVisible);*****/
QString UKUIPanel::positionToStr(IUKUIPanel::Position position)
{
    switch (position)
    {
    case UKUIPanel::PositionTop:
        return QString("Top");
    case UKUIPanel::PositionLeft:
        return QString("Left");
    case UKUIPanel::PositionRight:
        return QString("Right");
    case UKUIPanel::PositionBottom:
        return QString("Bottom");
    }

    return QString();
}

UKUIPanel::UKUIPanel(const QString &configGroup, UKUi::Settings *settings, const QString &secondaryOutput) :
    QFrame(nullptr),
    m_secondaryOutput(secondaryOutput),
    m_settings(settings),
    m_configGroup(configGroup),
    m_plugins{nullptr},
    m_standaloneWindows{new WindowNotifier},
    m_panelSize(46),
    m_iconSize(32),
    m_lineCount(0),
    m_length(0),
    m_alignment(AlignmentLeft),
    m_position(IUKUIPanel::PositionBottom),
    m_screenNum(0), //whatever (avoid conditional on uninitialized value)
    m_actualScreenNum(0),
    m_visibleMargin(true),
    m_hidden(false),
    m_animationTime(0),
    m_reserveSpace(true),
    m_animation(nullptr)
{
    qDebug()<<"Panel :: Constructor start";
    //You can find information about the flags and widget attributes in your
    //Qt documentation or at https://doc.qt.io/qt-5/qt.html
    //Qt::FramelessWindowHint = Produces a borderless window. The user cannot
    //move or resize a borderless window via the window system. On X11, ...
    //Qt::WindowStaysOnTopHint = Informs the window system that the window
    //should stay on top of all other windows. Note that on ...
    Qt::WindowFlags flags = Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint;

    // NOTE: by PCMan:
    // In Qt 4, the window is not activated if it has Qt::WA_X11NetWmWindowTypeDock.
    // Since Qt 5, the default behaviour is changed. A window is always activated on mouse click.
    // Please see the source code of Qt5: src/plugins/platforms/xcb/qxcbwindow.cpp.
    // void QXcbWindow::handleButtonPressEvent(const xcb_button_press_event_t *event)
    // This new behaviour caused ukui bug #161 - Cannot minimize windows from panel 1 when two task managers are open
    // Besides, this breaks minimizing or restoring windows when clicking on the taskbar buttons.
    // To workaround this regression bug, we need to add this window flag here.
    // However, since the panel gets no keyboard focus, this may decrease accessibility since
    // it's not possible to use the panel with keyboards. We need to find a better solution later.

    /*部分组建在点击任务栏空白位置的时候，无法收回窗口，想要正常收回窗口，需要取消下面的窗口属性或者其他应用监听点击taskbar的点击信号
     * 不使用此窗口属性则需要在开始菜单，任务视图，快速启动栏三个界面组件中设置　setFocusPolicy(Qt::NoFocus);
     */
    flags |= Qt::WindowDoesNotAcceptFocus;

    setWindowFlags(flags);
    //Adds _NET_WM_WINDOW_TYPE_DOCK to the window's _NET_WM_WINDOW_TYPE X11 window property. See https://standards.freedesktop.org/wm-spec/ for more details.
    setAttribute(Qt::WA_X11NetWmWindowTypeDock);
    //Enables tooltips for inactive windows.
    setAttribute(Qt::WA_AlwaysShowToolTips);
    //Indicates that the widget should have a translucent background, i.e., any non-opaque regions of the widgets will be translucent because the widget will have an alpha channel. Setting this ...
    setAttribute(Qt::WA_TranslucentBackground);
    //Allows data from drag and drop operations to be dropped onto the widget (see QWidget::setAcceptDrops()).
    setAttribute(Qt::WA_AcceptDrops);

    setWindowTitle("UKUI Panel");
    setObjectName(QString("UKUIPanel %1").arg(configGroup));
    qDebug()<<"Panel :: UKuiPanel setAttribute finished";

    //初始化参数调整
    const bool preview = qEnvironmentVariableIsSet("UKUI_PANEL_PREVIEW");
    if (!qEnvironmentVariableIsSet("UKUI_PANEL_REPLACEMENT")) {
        PanelCommission::panelConfigFileValueInit(true);
        PanelCommission::panelConfigFileReset(true);
    }
    qDebug()<<"Panel :: PanelCommission config finished";
    //初始化DBus接口
    const bool previewStatusService = qEnvironmentVariableIsSet("UKUI_PANEL_FULL_PREVIEW") &&
                                      m_configGroup == QStringLiteral("status");
    if ((!preview || previewStatusService) && m_secondaryOutput.isEmpty()) {
        auto *dbus = new UKuiPanelInformation(this);
        new PanelAdaptor(dbus);
        auto bus = QDBusConnection::sessionBus();
        if (!bus.registerService("org.ukui.panel") || !bus.registerObject("/panel/position", dbus))
            qWarning() << "Panel D-Bus registration:" << bus.lastError().message();
    }
    //初始化判断是否为wayland环境，如果是wayland,则任务栏隐藏无动画，且鼠标再次移开任务栏的隐藏操作需要特殊处理
    QString platform = QGuiApplication::platformName();
    if(platform.startsWith(QLatin1String("wayland"),Qt::CaseInsensitive)) {
        m_isWaylandEnv =true;
    } else {
        m_isWaylandEnv = false;
    }

    //UKUIPanel (inherits QFrame) -> lav (QGridLayout) -> UKUIPanelWidget (QFrame) -> UKUIPanelLayout
    UKUIPanelWidget = new QFrame(this);
    UKUIPanelWidget->setObjectName("BackgroundWidget");
    if (!(qEnvironmentVariableIsSet("UKUI_PANEL_DOCK_SESSION") && m_configGroup == QStringLiteral("dock"))) {
        QGridLayout* lav = new QGridLayout();
        lav->setContentsMargins(0, 0, 0, 0);
        setLayout(lav);
        this->layout()->addWidget(UKUIPanelWidget);
    }

    m_layout = new UKUIPanelLayout(UKUIPanelWidget);
    connect(m_layout, &UKUIPanelLayout::pluginMoved, this, &UKUIPanel::pluginMoved);
    UKUIPanelWidget->setLayout(m_layout);
    m_layout->setLineCount(m_lineCount);

    mDelaySave.setSingleShot(true);
    mDelaySave.setInterval(SETTINGS_SAVE_DELAY);
    connect(&mDelaySave, SIGNAL(timeout()), this, SLOT(saveSettings()));

    m_hideTimer.setSingleShot(true);
    m_hideTimer.setInterval(PANEL_HIDE_DELAY);
    connect(&m_hideTimer, SIGNAL(timeout()), this, SLOT(hidePanelWork()));

    QTimer::singleShot(60 * 1000, this, [this] { connectToServer(); });
    m_showDelayTimer.setSingleShot(true);
    m_showDelayTimer.setInterval(PANEL_SHOW_DELAY);
    connect(&m_showDelayTimer, &QTimer::timeout, [this] { showPanel(m_animationTime > 0); });

        /* 监听屏幕分辨路改变resized　和屏幕数量改变screenCountChanged
         * 或许存在无法监听到分辨率改变的情况（qt5.6），若出现则可换成
         * connect(QApplication::primaryScreen(),&QScreen::geometryChanged, this,&UKUIPanel::ensureVisible);
         */
    connect(qApp, &QGuiApplication::primaryScreenChanged, this, &UKUIPanel::ensureVisible);
    connect(QApplication::desktop(), &QDesktopWidget::resized, this, &UKUIPanel::ensureVisible);
    connect(QApplication::desktop(), &QDesktopWidget::screenCountChanged, this, &UKUIPanel::ensureVisible);

    // connecting to QDesktopWidget::workAreaResized shouldn't be necessary,
    // as we've already connceted to QDesktopWidget::resized, but it actually
    connect(QApplication::desktop(), &QDesktopWidget::workAreaResized,
            this, &UKUIPanel::ensureVisible);
    //适配KScreen后，分辨率改变的信号无法获取，需要从SettingsDaemon拿分辨率改变的信号
    QDBusConnection::sessionBus().connect(QString(USD_SERVICE),
                                          QString(USD_XRANDER_PATH),
                                          QString(USD_XRANDER_INTERFACE),
                                          QString(PRIMARY_CHANGED),
                                          this, SLOT(primaryChangedSlot(int, int, int, int, int)));

    UKUIPanelApplication *a = reinterpret_cast<UKUIPanelApplication*>(qApp);
    if (auto *screen = QGuiApplication::primaryScreen())
        m_primaryScreenGeometry = screen->geometry();
    KScreen::GetConfigOperation *op = new KScreen::GetConfigOperation();
    connect(op, &KScreen::GetConfigOperation::finished, this, [this](KScreen::ConfigOperation *op) {
        configWatch(op);
    });

    connect(UKUi::Settings::globalSettings(), SIGNAL(settingsChanged()), this, SLOT(update()));

    connect(m_standaloneWindows.data(), &WindowNotifier::firstShown, [this] { showPanel(true); });
    connect(m_standaloneWindows.data(), &WindowNotifier::lastHidden, this, &UKUIPanel::hidePanel);

    const QByteArray id(PANEL_SETTINGS);
    if (QGSettings::isSchemaInstalled(PANEL_SETTINGS)) {
        m_gsettings = new QGSettings(id, QByteArray(), this);
        m_gsettingsKeys = m_gsettings->keys();
        if (m_gsettingsKeys.contains(PANEL_POSITION_KEY)) {
            setPosition(0,intToPosition(m_gsettings->get(PANEL_POSITION_KEY).toInt(),PositionBottom),true);
        }
        if (m_gsettingsKeys.contains(HIDE_PANEL_KEY)) {
            m_hidable = m_gsettings->get(HIDE_PANEL_KEY).toBool();
        }
        if (m_gsettingsKeys.contains(LOCK_PANEL_KEY)) {
            m_lockPanel = m_gsettings->get(LOCK_PANEL_KEY).toBool();
        }
        connect(m_gsettings, &QGSettings::changed, this, [=] (const QString &key){
            if (key == ICON_SIZE_KEY) {
                setIconSize(m_gsettings->get(ICON_SIZE_KEY).toInt(), true);
            }
            if (key == PANEL_SIZE_KEY) {
                setPanelSize(m_gsettings->get(PANEL_SIZE_KEY).toInt(), true);
            }
            if (key == PANEL_POSITION_KEY) {
                setPosition(0, intToPosition(m_gsettings->get(PANEL_POSITION_KEY).toInt(), PositionBottom), true);
            }
            if (key == HIDE_PANEL_KEY)
                setHidable(m_gsettings->get(HIDE_PANEL_KEY).toBool(), false);
            if (key == LOCK_PANEL_KEY) {
                m_lockPanel = m_gsettings->get(LOCK_PANEL_KEY).toBool();
            }
        });
    }
    if (m_gsettingsKeys.contains(PANEL_SIZE_KEY)) {
        setPanelSize(m_gsettings->get(PANEL_SIZE_KEY).toInt(),true);
    }
    if (m_gsettingsKeys.contains(ICON_SIZE_KEY)) {
        setIconSize(m_gsettings->get(ICON_SIZE_KEY).toInt(),true);
    }
    if (m_gsettingsKeys.contains(PANEL_POSITION_KEY)) {
        setPosition(0,intToPosition(m_gsettings->get(PANEL_POSITION_KEY).toInt(),PositionBottom),true);
    }

    qDebug()<<"Panel :: setGeometry finished";

    readSettings();
    if (qEnvironmentVariableIsSet("UKUI_PANEL_DUAL_PREVIEW")) {
        const bool dock = m_configGroup == QStringLiteral("dock");
        setPosition(m_screenNum, dock ? PositionBottom : PositionTop, false);
        const bool formal = qEnvironmentVariableIsSet("UKUI_PANEL_DOCK_SESSION");
        setPanelSize(dock ? 72 : (formal ? 44 : 32), false);
        setIconSize(dock ? 44 : (formal ? 30 : 22), false);
        m_hidable = dock && formal &&
            m_settings->value(m_configGroup + QStringLiteral("/auto-hide"), true).toBool();
        if (dock) {
            m_dockBounceOnMessage = m_settings->value(m_configGroup + QStringLiteral("/bounce-on-message"), true).toBool();
            qApp->setProperty("dockBounceOnMessage", m_dockBounceOnMessage);
        }
        m_lockPanel = true;
        m_reserveSpace = formal && (!dock || !m_hidable);
    } else if (preview) {
        setPosition(m_screenNum, PositionTop, false);
    }

    ensureVisible();
	
    qDebug()<<"Panel :: loadPlugins start";
    loadPlugins();
    qDebug()<<"Panel :: loadPlugins finished";
    if (qEnvironmentVariableIsSet("UKUI_PANEL_DUAL_PREVIEW") && m_configGroup == QStringLiteral("status")) {
        initStatusBarWidgets();
    }
    if (qEnvironmentVariableIsSet("UKUI_PANEL_DUAL_PREVIEW") && m_configGroup == QStringLiteral("dock")) {
        auto *resizeTimer = new QTimer(this);
        connect(resizeTimer, &QTimer::timeout, this, [this] {
            if (isVisible())
                setPanelGeometry();
            if (isVisible() && !m_dockShellSurface)
                updateWmStrut();
        });
        resizeTimer->start(250);
    }

    setPanelHide(false);
    auto bus = QDBusConnection::sessionBus();
    auto tabletMode = QDBusMessage::createMethodCall("com.kylin.statusmanager.interface", "/",
                            "com.kylin.statusmanager.interface", "get_current_tabletmode");
    auto *watcher = new QDBusPendingCallWatcher(bus.asyncCall(tabletMode, 750), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this,
            [this](QDBusPendingCallWatcher *finished) {
        QDBusPendingReply<bool> reply = *finished;
        finished->deleteLater();
        if (reply.isError())
            qDebug() << "Panel tablet mode query:" << reply.error().name();
        else
            setPanelHide(reply.value());
    });
    bus.connect("com.kylin.statusmanager.interface", "/", "com.kylin.statusmanager.interface",
                "mode_change_signal", this, SLOT(setPanelHide(bool)));

    if (!preview && m_secondaryOutput.isEmpty()) {
        auto startup = QDBusMessage::createMethodCall(UKUI_SERVICE, UKUI_PATH, UKUI_INTERFACE,
                                                      "startupfinished");
        startup << QStringLiteral("ukui-panel") << QStringLiteral("finish");
        bus.call(startup, QDBus::NoBlock);
    }
    // show it the first time, despite setting
    if (m_hidable) {
        showPanel(false);
        hidePanel();
    }

    styleAdjust();
    qDebug()<<"Panel :: UKuiPanel  finished";

}

void UKUIPanel::configWatch(KScreen::ConfigOperation *op)
{
    m_config = op->config();
    if (m_config.isNull())
        return;

    KScreen::ConfigMonitor::instance()->addConfig(m_config);

    const auto updateOutput = [this] {
        ensureVisible();
    };
    connect(m_config.data(), &KScreen::Config::primaryOutputChanged, this, [this] {
        m_primaryOutputRect = QRect();
        ensureVisible();
    });
    connect(m_config.data(), &KScreen::Config::outputAdded, this, updateOutput);
    connect(m_config.data(), &KScreen::Config::outputRemoved, this, updateOutput);
    ensureVisible();
}

void UKUIPanel::setPanelHide(bool model)
{
    m_tabletHidden = model;
    if (m_tabletHidden || m_fullscreenHidden) {
        hide();
    } else {
        //切换平板模式任务栏hide后再切回来，任务栏的surface发生了改变。wayland下需要重新设置dock属性
        setAttribute(Qt::WA_X11NetWmWindowTypeDock);
        show();
        KWindowSystem::setType(effectiveWinId(), NET::Dock);
        realign();
    }   
}

void UKUIPanel::setFullscreenHidden(bool hidden)
{
    if (m_fullscreenHidden == hidden)
        return;

    m_fullscreenHidden = hidden;
    qInfo() << "Panel fullscreen hidden:" << (targetScreen() ? targetScreen()->name() : QString())
            << hidden;
    if (hidden) {
        m_hideTimer.stop();
        m_showDelayTimer.stop();
        if (m_animation)
            m_animation->stop();
        if (m_dockSlideAnimation) {
            m_dockSlideAnimation->stop();
            m_dockSlideHeight = m_hidden ? PANEL_HIDE_SIZE : panelSize() + 12;
        }
        if (isVisible() && !m_isWaylandEnv)
            KWindowSystem::setExtendedStrut(effectiveWinId(), 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
        QWidget::hide();
    } else if (!m_tabletHidden) {
        setPanelHide(false);
        if (windowHandle())
            kdk::WindowManager::setGeometry(windowHandle(), caculPanelGeometry(m_primaryScreenGeometry));
        hidePanel();
    }
}

void UKUIPanel::readSettings()
{
    // Read settings ......................................
    m_settings->beginGroup(m_configGroup);

    m_visibleMargin = m_settings->value(CFG_KEY_VISIBLE_MARGIN, m_visibleMargin).toBool();
    m_animationTime = m_settings->value(CFG_KEY_ANIMATION, m_animationTime).toInt();
    m_showDelayTimer.setInterval(m_settings->value(CFG_KEY_SHOW_DELAY, m_showDelayTimer.interval()).toInt());

    // By default we are using size & count from theme.
    setLineCount(m_settings->value(CFG_KEY_LINECNT, PANEL_DEFAULT_LINE_COUNT).toInt(), false);

    setLength(m_settings->value(CFG_KEY_LENGTH, 100).toInt(),
              m_settings->value(CFG_KEY_PERCENT, true).toBool(),
              false);
    m_screenNum = m_settings->value(CFG_KEY_SCREENNUM, QApplication::desktop()->primaryScreen()).toInt();
    m_outputName = qEnvironmentVariable("UKUI_PANEL_OUTPUT", m_settings->value("output").toString());
//    setPosition(mScreenNum,
//                strToPosition(mSettings->value(CFG_KEY_POSITION).toString(), PositionBottom),
//                false);
    setAlignment(Alignment(m_settings->value(CFG_KEY_ALIGNMENT, m_alignment).toInt()), false);
    m_reserveSpace = m_settings->value(CFG_KEY_RESERVESPACE, true).toBool();

    m_settings->endGroup();

}

void UKUIPanel::saveSettings(bool later)
{
    if (!m_secondaryOutput.isEmpty())
        return;
    mDelaySave.stop();
    if (later) {
        mDelaySave.start();
        return;
    }

    m_settings->beginGroup(m_configGroup);

    //Note: save/load of plugin names is completely handled by mPlugins object
    //mSettings->setValue(CFG_KEY_PLUGINS, mPlugins->pluginNames());

    m_settings->setValue(CFG_KEY_LINECNT, m_lineCount);

    m_settings->setValue(CFG_KEY_LENGTH, m_length);
    m_settings->setValue(CFG_KEY_PERCENT, m_lengthInPercents);

    m_settings->setValue(CFG_KEY_SCREENNUM, m_screenNum);

    m_settings->setValue(CFG_KEY_ALIGNMENT, m_alignment);

    m_settings->setValue(CFG_KEY_RESERVESPACE, m_reserveSpace);

    m_settings->setValue(CFG_KEY_VISIBLE_MARGIN, m_visibleMargin);
    m_settings->setValue(CFG_KEY_ANIMATION, m_animationTime);
    m_settings->setValue(CFG_KEY_SHOW_DELAY, m_showDelayTimer.interval());

    m_settings->endGroup();
}


/*确保任务栏在调整分辨率和增加·屏幕之后能保持显示正常*/
QScreen *UKUIPanel::targetScreen() const
{
    const QString output = m_secondaryOutput.isEmpty() ? m_outputName : m_secondaryOutput;
    if (!output.isEmpty()) {
        for (auto *screen : QGuiApplication::screens()) {
            if (screen->name() == output)
                return screen;
        }
    }
    if (!m_secondaryOutput.isEmpty())
        return nullptr;
    if (m_config) {
        if (const auto primary = m_config->primaryOutput()) {
            if (primary->isConnected() && primary->isEnabled()) {
                for (auto *screen : QGuiApplication::screens()) {
                    if (screen->name() == primary->name())
                        return screen;
                }
            }
        }
    }
    if (!m_primaryOutputRect.isEmpty()) {
        for (auto *screen : QGuiApplication::screens()) {
            if (screen->geometry() == m_primaryOutputRect)
                return screen;
        }
    }
    return QGuiApplication::primaryScreen();
}

void UKUIPanel::ensureVisible()
{
    auto *target = targetScreen();
    if (!target)
        return;

    const auto screens = QGuiApplication::screens();
    m_actualScreenNum = screens.indexOf(target);
    if (m_primaryScreenGeometry != target->geometry() ||
        (windowHandle() && windowHandle()->screen() != target)) {
        qInfo() << "Panel output:" << target->name() << target->geometry();
    }
    m_primaryScreenGeometry = target->geometry();
    if (windowHandle() && windowHandle()->screen() != target) {
        m_lastPanelGeometry = QRect();
        windowHandle()->setScreen(target);
        if (isVisible())
            KWindowSystem::setType(effectiveWinId(), NET::Dock);
    }
    realign();
}

void UKUIPanel::primaryChangedSlot(int x, int y, int w, int h, int r)
{
    qDebug() << "Panel primary output notification:" << x << y << w << h << r;
    if (w > 0 && h > 0)
        m_primaryOutputRect = QRect(x, y, w, h);
    ensureVisible();
}

UKUIPanel::~UKUIPanel()
{
    m_layout->setEnabled(false);
    delete m_animation;
    delete m_interface;
//    delete mConfigDialog.data();
    // do not save settings because of "user deleted panel" functionality saveSettings();
}


void UKUIPanel::show()
{
    if (m_tabletHidden || m_fullscreenHidden)
        return;
    QWidget::show();
    ensureVisible();
    KWindowSystem::setOnDesktop(effectiveWinId(), NET::OnAllDesktops);
}


QStringList pluginDesktopDirs()
{
    QStringList dirs;
    dirs << QString(getenv("UKUI_PANEL_PLUGINS_DIR")).split(':', QString::SkipEmptyParts);
    dirs << QString("%1/%2").arg(XdgDirs::dataHome(), "/ukui/ukui-panel");
    dirs << PLUGIN_DESKTOPS_DIR;
    return dirs;
}

/*加载pluginDesktopDirs 获取到的列表中的插件*/
void UKUIPanel::loadPlugins()
{
    QString names_key(m_configGroup);
    names_key += '/';
    names_key += QLatin1String(CFG_KEY_PLUGINS);
    m_plugins.reset(new PanelPluginsModel(this, names_key, pluginDesktopDirs()));

    connect(m_plugins.data(), &PanelPluginsModel::pluginAdded, m_layout, &UKUIPanelLayout::addPlugin);
    connect(m_plugins.data(), &PanelPluginsModel::pluginMovedUp, m_layout, &UKUIPanelLayout::moveUpPlugin);
    //reemit signals
    connect(m_plugins.data(), &PanelPluginsModel::pluginAdded, this, &UKUIPanel::pluginAdded);
    connect(m_plugins.data(), &PanelPluginsModel::pluginRemoved, this, &UKUIPanel::pluginRemoved);

    const auto plugins = m_plugins->plugins();
    for (auto const & plugin : plugins) {
        m_layout->addPlugin(plugin);
        connect(plugin, &Plugin::dragLeft, [this] { m_showDelayTimer.stop(); hidePanel();});
    }
}

void UKUIPanel::reloadPlugins(QString model){

    QStringList list=readConfig(model);
    checkPlugins(list);
    movePlugins(list);
}

QStringList UKUIPanel::readConfig(QString model){

    QStringList list;
    m_settings->beginGroup(m_configGroup);
    if(model=="pc") {
        list = m_settings->value(CFG_KEY_PLUGINS_PC).toStringList();
    } else {
        list = m_settings->value(CFG_KEY_PLUGINS_PAD).toStringList();
    }
    m_settings->endGroup();
    return list;
}

void UKUIPanel::checkPlugins(QStringList list){

    const auto plugins = m_plugins->plugins();
    for (auto const & plugin : plugins) {
        plugin->hide();
    }

    for(int i=0;i<list.size();i++) {
        if(m_plugins->pluginNames().contains(list[i])) {
            if(m_plugins->pluginByName(list[i])) {
                m_plugins->pluginByName(list[i])->show();
            }
        }
    }
}

void UKUIPanel::movePlugins(QStringList list)
{
    for(int i=0;i<m_layout->count();i++) {
        m_layout->removeItem(m_layout->itemAt(i));
    }
    const auto plugins = m_plugins->plugins();
    for (auto const & plugin : plugins) {
        if(!plugin->isHidden()) {
            m_layout->addWidget(plugin);
        }
    }
}


int UKUIPanel::getReserveDimension()
{
    if (qEnvironmentVariableIsSet("UKUI_PANEL_DOCK_SESSION") && m_configGroup == QStringLiteral("dock"))
        return m_reserveSpace ? panelSize() + 12 : 0;
    return m_hidable ? PANEL_HIDE_SIZE : qMax(PANEL_MINIMUM_SIZE, m_panelSize);
}

/* get primary screen changed in  990*/
void UKUIPanel::priScreenChanged(int x, int y, int width, int height)
{

    m_currentScreenRect.setRect(x, y, width, height);
    setPanelGeometry();
    realign();
}

QRect UKUIPanel::caculPanelGeometry(QRect primaryscreen) const
{
    const int thickness = m_hidden ? PANEL_HIDE_SIZE : qMax(PANEL_MINIMUM_SIZE, m_panelSize);
    QRect rect = primaryscreen;
    if (qEnvironmentVariableIsSet("UKUI_PANEL_DUAL_PREVIEW") && m_configGroup == QStringLiteral("dock")) {
        int contentWidth = 72;
        if (m_plugins) {
            if (auto *plugin = m_plugins->pluginByName(QStringLiteral("taskbar"))) {
                auto *area = qobject_cast<QScrollArea *>(plugin->widget());
                if (area && area->widget())
                    contentWidth = qMax(contentWidth, area->widget()->width());
            }
        }
        const int width = qMin(primaryscreen.width() - 24, contentWidth + 24);
        const int oldPanelHeight = qEnvironmentVariableIntValue("UKUI_PANEL_DOCK_OFFSET");
        if (qEnvironmentVariableIsSet("UKUI_PANEL_DOCK_SESSION")) {
            // The transparent bottom margin keeps the edge trigger under the
            // pointer as the Dock expands, preventing an immediate leave event.
            const int fullHeight = panelSize() + 12;
            const int height = m_dockSlideHeight >= 0
                ? qBound(PANEL_HIDE_SIZE, m_dockSlideHeight, fullHeight)
                : (m_hidden ? PANEL_HIDE_SIZE : fullHeight);
            return QRect(primaryscreen.center().x() - width / 2,
                         primaryscreen.bottom() - height + 1, width, height);
        }
        return QRect(primaryscreen.center().x() - width / 2, primaryscreen.bottom() - oldPanelHeight - thickness - 12,
                     width, thickness);
    }
    if (isHorizontal()) {
        rect.setHeight(thickness);
        if (m_position == PositionBottom)
            rect.moveBottom(primaryscreen.bottom());
    } else {
        rect.setWidth(thickness);
        if (m_position == PositionRight)
            rect.moveRight(primaryscreen.right());
    }
    return rect;
}

void UKUIPanel::setPanelGeometry(bool animate)
{
    if (m_primaryScreenGeometry.isEmpty())
        return;

    const QRect rect = caculPanelGeometry(m_primaryScreenGeometry);
    const bool formalDock = qEnvironmentVariableIsSet("UKUI_PANEL_DOCK_SESSION") &&
                            m_configGroup == QStringLiteral("dock");
    const bool dockContentVisible = !m_hidden || (formalDock && rect.height() > PANEL_HIDE_SIZE);
    UKUIPanelWidget->setVisible(dockContentVisible);
    if (formalDock) {
        // Keep the icons at their full size and clip the moving surface at
        // the screen edge, so the Dock slides without squeezing its contents.
        UKUIPanelWidget->setGeometry(0, 0, rect.width(), panelSize() + 12);
    }
    const bool geometryChanged = (formalDock || m_isWaylandEnv)
                                     ? (rect != m_lastPanelGeometry || size() != rect.size())
                                     : rect != geometry();
    if (geometryChanged) {
        m_lastPanelGeometry = rect;
        if (formalDock)
            m_lastDockGeometry = rect;
        setFixedSize(rect.size());
        if (animate && !m_hidable && !m_isWaylandEnv) {
            setPanelAnimation(geometry(), rect);
        } else {
            setMargins();
            kdk::WindowManager::setGeometry(this->windowHandle(), rect);
        }
        updateBlurEffect();
    }

    const bool previewStatusService = qEnvironmentVariableIsSet("UKUI_PANEL_FULL_PREVIEW") &&
                                      m_configGroup == QStringLiteral("status");
    if ((qEnvironmentVariableIsSet("UKUI_PANEL_PREVIEW") && !previewStatusService) || !m_secondaryOutput.isEmpty())
        return;

    QDBusMessage message =QDBusMessage::createSignal("/panel/position", "org.ukui.panel", "UKuiPanelPosition");
    QList<QVariant> args;
    args.append(m_primaryScreenGeometry.x());
    args.append(m_primaryScreenGeometry.y());
    args.append(m_primaryScreenGeometry.width());
    args.append(m_primaryScreenGeometry.height());
    args.append(panelSize());
    args.append(previewStatusService ? int(m_position) : m_gsettings->get(PANEL_POSITION_KEY).toInt());
    message.setArguments(args);
    QDBusConnection::sessionBus().send(message);
}

void UKUIPanel::setPanelAnimation(QRect startrect, QRect endrect)
{
    if (m_animation == nullptr) {
        m_animation = new QPropertyAnimation(this, "geometry");
        m_animation->setEasingCurve(QEasingCurve::Linear);
        //Note: for hiding, the margins are set after animation is finished
        connect(m_animation, &QAbstractAnimation::finished, [this] { if (m_hidden) setMargins(); });
    }
    m_animation->setDuration(m_animationTime);
    m_animation->setStartValue(startrect);
    m_animation->setEndValue(endrect);
    //Note: for showing-up, the margins are removed instantly
    if (!m_hidden) {
        setMargins();
    }
    m_animation->start();
}

/*设置边距*/
void UKUIPanel::setMargins()
{
    const bool sliding = qEnvironmentVariableIsSet("UKUI_PANEL_DOCK_SESSION") &&
                         m_configGroup == QStringLiteral("dock") && m_dockSlideHeight > PANEL_HIDE_SIZE;
    if (m_hidden && !sliding) {
        if (isHorizontal()) {
            if (m_position == IUKUIPanel::PositionTop)
                m_layout->setContentsMargins(0, 0, 0, PANEL_HIDE_SIZE);
            else
                m_layout->setContentsMargins(0, PANEL_HIDE_SIZE, 0, 0);
        } else {
            if (m_position == IUKUIPanel::PositionLeft)
                m_layout->setContentsMargins(0, 0, PANEL_HIDE_SIZE, 0);
            else
                m_layout->setContentsMargins(PANEL_HIDE_SIZE, 0, 0, 0);
        }
        if (!m_visibleMargin)
            setWindowOpacity(0.0);
    } else {
        if (qEnvironmentVariableIsSet("UKUI_PANEL_DUAL_PREVIEW") && m_configGroup == QStringLiteral("dock"))
            m_layout->setContentsMargins(12, 0, 12, qEnvironmentVariableIsSet("UKUI_PANEL_DOCK_SESSION") ? 12 : 0);
        else
            m_layout->setContentsMargins(0, 0, 0, 0);
        if (!m_visibleMargin)
            setWindowOpacity(1.0);
    }
}

/*
 *　ukui-panel　的实时调整功能
 *　QEvent::LayoutRequest　能监听到widget should be relayouted时候的信号
 *　emit realigned()　信号在PanelPluginsModel类中传给插件的realign函数
 * 所有的插件类都需要重写这个函数用以跟任务栏的位置保持一致
 * UKUIPanel::event -> UKUIPanel::realign() -> Plugin::realign() ->UKUITrayPlugin:realign
*/
void UKUIPanel::realign()
{
    emit realigned();
    if (!isVisible())
        return;

    setPanelGeometry();
    updateStatusBarWidgetsGeometry();

    // Reserve our space on the screen ..........
    // It's possible that our geometry is not changed, but screen resolution is changed,
    // so resetting WM_STRUT is still needed. To make it simple, we always do it.
    updateWmStrut();
}


// Update the _NET_WM_PARTIAL_STRUT and _NET_WM_STRUT properties for the window
void UKUIPanel::updateWmStrut()
{
    const bool formal = qEnvironmentVariableIsSet("UKUI_PANEL_DOCK_SESSION");
    if (qEnvironmentVariableIsSet("UKUI_PANEL_PREVIEW") && !formal)
        return;

    WId wid = effectiveWinId();
    if(wid == 0 || !isVisible())
        return;

    if (formal && m_isWaylandEnv) {
        using namespace KWayland::Client;
        // The SDK already creates the shell surface when positioning the
        // panel. Reuse it to ask KWin to reserve space or allow overlap.
        auto *surface = Surface::fromWindow(windowHandle());
        auto *shell = surface ? PlasmaShellSurface::get(surface) : nullptr;
        if (shell && shell->isValid()
            && (m_dockShellSurface != shell || m_lastDockReserveSpace != m_reserveSpace)) {
            shell->setRole(PlasmaShellSurface::Role::Panel);
            shell->setPanelBehavior(m_reserveSpace ? PlasmaShellSurface::PanelBehavior::AlwaysVisible
                                                  : PlasmaShellSurface::PanelBehavior::WindowsGoBelow);
            m_dockShellSurface = shell;
            m_lastDockReserveSpace = m_reserveSpace;
            qInfo() << "Panel work area:" << m_configGroup << (m_reserveSpace ? "reserved" : "overlay");
        }
        return;
    }

    if (m_reserveSpace) {
        const QRect wholeScreen = QApplication::desktop()->geometry();
        const QRect rect = geometry();
        // NOTE: https://standards.freedesktop.org/wm-spec/wm-spec-latest.html
        // Quote from the EWMH spec: " Note that the strut is relative to the screen edge, and not the edge of the xinerama monitor."
        // So, we use the geometry of the whole screen to calculate the strut rather than using the geometry of individual monitors.
        // Though the spec only mention Xinerama and did not mention XRandR, the rule should still be applied.
        // At least openbox is implemented like this.

        switch (m_position)
        {
        case UKUIPanel::PositionTop:
            KWindowSystem::setExtendedStrut(wid,
                                            /* Left   */  0, 0, 0,
                                            /* Right  */  0, 0, 0,
                                            /* Top    */  getReserveDimension(), rect.left(), rect.right(),
                                            /* Bottom */  0, 0, 0
                                            );
            break;

        case UKUIPanel::PositionBottom:
            KWindowSystem::setExtendedStrut(wid,
                                            /* Left   */  0, 0, 0,
                                            /* Right  */  0, 0, 0,
                                            /* Top    */  0, 0, 0,
                                            /* Bottom */  getReserveDimension(), rect.left(), rect.right()
                                            );
            break;

        case UKUIPanel::PositionLeft:
            KWindowSystem::setExtendedStrut(wid,
                                            /* Left   */  getReserveDimension(), rect.top(), rect.bottom(),
                                            /* Right  */  0, 0, 0,
                                            /* Top    */  0, 0, 0,
                                            /* Bottom */  0, 0, 0
                                            );

            break;

        case UKUIPanel::PositionRight:
            KWindowSystem::setExtendedStrut(wid,
                                            /* Left   */  0, 0, 0,
                                            /* Right  */  getReserveDimension(), rect.top(), rect.bottom(),
                                            /* Top    */  0, 0, 0,
                                            /* Bottom */  0, 0, 0
                                            );
            break;
        }
    } else
    {
        KWindowSystem::setExtendedStrut(wid,
                                        /* Left   */  0, 0, 0,
                                        /* Right  */  0, 0, 0,
                                        /* Top    */  0, 0, 0,
                                        /* Bottom */  0, 0, 0
                                        );
    }
}


/*设置任务栏高度*/
void UKUIPanel::setPanelSize(int value, bool save)
{
    if (m_panelSize != value) {
        m_panelSize = value;
        realign();

        if (save)
            saveSettings(true);
    }
}

/*设置任务栏图标大小*/
void UKUIPanel::setIconSize(int value, bool save)
{
    if (m_iconSize != value) {
        m_iconSize = value;
        m_layout->setLineSize(m_iconSize);

        if (save)
            saveSettings(true);

        realign();
    }
}

void UKUIPanel::setLineCount(int value, bool save)
{
    if (m_lineCount != value) {
        m_lineCount = value;
        m_layout->setEnabled(false);
        m_layout->setLineCount(m_lineCount);
        m_layout->setEnabled(true);

        if (save)
            saveSettings(true);

        realign();
    }
}

void UKUIPanel::setLength(int length, bool inPercents, bool save)
{
    if (m_length == length &&
            m_lengthInPercents == inPercents)
        return;

    m_length = length;
    m_lengthInPercents = inPercents;

    if (save)
        saveSettings(true);

    realign();
}

void UKUIPanel::setPosition(int screen, IUKUIPanel::Position position, bool save)
{
    if (m_screenNum == screen &&
            m_position == position)
        return;

    m_actualScreenNum = screen;
    m_position = position;
    m_layout->setPosition(m_position);

    if (save) {
        m_screenNum = screen;
        saveSettings(true);
    }

    ensureVisible();
    if (m_gsettings && !qEnvironmentVariableIsSet("UKUI_PANEL_REPLACEMENT"))
        m_gsettings->set(PANEL_POSITION_KEY, position);
    QRect rect = caculPanelGeometry(m_primaryScreenGeometry);
    kdk::WindowManager::setGeometry(this->windowHandle(), rect);
}

void UKUIPanel::setAlignment(Alignment value, bool save)
{
    if (m_alignment == value)
        return;

    m_alignment = value;

    if (save)
        saveSettings(true);

    realign();
}



QRect UKUIPanel::globalGeometry() const
{
    // The Wayland plugin cannot report global position of a top-level surface.
    if ((QGuiApplication::platformName().startsWith(QLatin1String("wayland")) ||
         qEnvironmentVariableIsSet("UKUI_PANEL_DUAL_PREVIEW")) &&
        !m_primaryScreenGeometry.isEmpty())
        return caculPanelGeometry(m_primaryScreenGeometry);
    return geometry();
}

bool UKUIPanel::event(QEvent *event)
{
    switch (event->type())
    {
    case QEvent::ContextMenu:
        showPopupMenu();
        break;

    case QEvent::LayoutRequest:
        emit realigned();
        break;

    case QEvent::WinIdChange:
    {
        // qDebug() << "WinIdChange" << hex << effectiveWinId();
        if(effectiveWinId() == 0)
            break;
        m_lastDockGeometry = QRect();
        m_dockShellSurface.clear();

        // Sometimes Qt needs to re-create the underlying window of the widget and
        // the winId() may be changed at runtime. So we need to reset all X11 properties
        // when this happens.
        //qDebug() << "WinIdChange" << hex << effectiveWinId() << "handle" << windowHandle() << windowHandle()->screen();

        // Qt::WA_X11NetWmWindowTypeDock becomes ineffective in Qt 5
        // See QTBUG-39887: https://bugreports.qt-project.org/browse/QTBUG-39887
        // Let's use KWindowSystem for that
        KWindowSystem::setType(effectiveWinId(), NET::Dock);

        updateWmStrut(); // reserve screen space for the panel
        KWindowSystem::setOnAllDesktops(effectiveWinId(), true);
        updateBlurEffect();
        break;
    }
    case QEvent::PaletteChange:
    case QEvent::ApplicationPaletteChange:
        updateBlurEffect();
        update();
        break;
    case QEvent::DragEnter:
        dynamic_cast<QDropEvent *>(event)->setDropAction(Qt::IgnoreAction);
        event->accept();
        //no break intentionally
    case QEvent::Enter:
        m_showDelayTimer.start();
        break;

    case QEvent::Leave:
        setCursor(Qt::ArrowCursor);
        m_showDelayTimer.stop();
        hidePanel();
        break;
    case QEvent::DragLeave:
        m_showDelayTimer.stop();
        hidePanel();
        break;

    default:
        break;
    }

    return QFrame::event(event);
}

void UKUIPanel::showEvent(QShowEvent *event)
{
    QFrame::showEvent(event);
    realign();
    updateBlurEffect();
}

void UKUIPanel::updateBlurEffect()
{
    const WId wid = effectiveWinId();
    if (wid == 0)
        return;

    const bool dualPreview = qEnvironmentVariableIsSet("UKUI_PANEL_DUAL_PREVIEW");
    const bool dock = dualPreview && m_configGroup == QStringLiteral("dock");
    const bool formalDock = qEnvironmentVariableIsSet("UKUI_PANEL_DOCK_SESSION") && dock;
    const bool dark = palette().color(QPalette::Window).lightness() < 128;

    const qreal contrast = dark ? 1.12 : 1.08;
    const qreal intensity = dark ? 0.85 : 1.15;
    const qreal saturation = dark ? 1.30 : 1.25;

    if (dock) {
        const bool dockContentVisible = !m_hidden || (formalDock && height() > PANEL_HIDE_SIZE);
        QRegion blurRegion;
        if (dockContentVisible && width() > 0 && height() > 0) {
            QPainterPath outline;
            QRectF glassRect(0, 0, width(), formalDock ? panelSize() : height());
            outline.addRoundedRect(glassRect, 20, 20);
            blurRegion = QRegion(outline.toFillPolygon().toPolygon())
                             .intersected(QRegion(0, 0, width(), height()));
        }
        KWindowEffects::enableBlurBehind(wid, dockContentVisible, blurRegion);
        KWindowEffects::enableBackgroundContrast(wid, dockContentVisible,
                                                 contrast, intensity, saturation, blurRegion);
        return;
    }

    const bool enabled = isVisible() && (!m_hidden || m_visibleMargin);
    KWindowEffects::enableBlurBehind(wid, enabled);
    KWindowEffects::enableBackgroundContrast(wid, enabled, contrast, intensity, saturation);
}

void UKUIPanel::styleAdjust()
{
    QString filename = QDir::homePath() + "/.config/ukui/panel-commission.ini";
    QSettings m_settings(filename, QSettings::IniFormat);
    m_settings.setIniCodec("UTF-8");

    m_settings.beginGroup("Transparency");
    QString transparency_action = m_settings.value("transparency", "").toString();
    if (transparency_action.isEmpty()) {
        transparency_action = "open";
    }
    m_settings.endGroup();

    const QByteArray transparency_id(TRANSPARENCY_SETTINGS);
    if(QGSettings::isSchemaInstalled(transparency_id)) {
        m_transparencyGsettings = new QGSettings(transparency_id, QByteArray(), this);

    m_transparency=m_transparencyGsettings->get(TRANSPARENCY_KEY).toDouble()*255;
    this->update();
    connect(m_transparencyGsettings, &QGSettings::changed, this, [=] (const QString &key){
        if(key==TRANSPARENCY_KEY && transparency_action=="open") {
            m_transparency=m_transparencyGsettings->get(TRANSPARENCY_KEY).toDouble()*255;
            this->update();
        }
     });
    } else {
        m_transparency = 0.75 * 255;
    }
}

void UKUIPanel::paintEvent(QPaintEvent *)
{
    QStyleOption opt;
    opt.init(this);
    QPainter p(this);
    p.setCompositionMode(QPainter::CompositionMode_Source);
    p.fillRect(rect(), Qt::transparent);
    p.setCompositionMode(QPainter::CompositionMode_SourceOver);
    p.setRenderHint(QPainter::Antialiasing);

    const bool dark = palette().color(QPalette::Window).lightness() < 128;

    if (qEnvironmentVariableIsSet("UKUI_PANEL_DUAL_PREVIEW")) {
        const bool dock = m_configGroup == QStringLiteral("dock");
        const bool formal = qEnvironmentVariableIsSet("UKUI_PANEL_DOCK_SESSION");
        if (dock && formal && m_hidden && height() <= PANEL_HIDE_SIZE)
            return;

        if (dock) {
            const QRectF glassRect = (formal ? QRectF(0, 0, width(), panelSize()) : QRectF(rect()))
                                         .adjusted(0.75, 0.75, -0.75, -0.75);
            QLinearGradient glassGrad(glassRect.topLeft(), glassRect.bottomLeft());
            if (dark) {
                glassGrad.setColorAt(0.0, QColor(56, 60, 70, 128));
                glassGrad.setColorAt(1.0, QColor(28, 31, 38, 108));
            } else {
                glassGrad.setColorAt(0.0, QColor(255, 255, 255, 118));
                glassGrad.setColorAt(1.0, QColor(235, 240, 248, 88));
            }
            p.setBrush(glassGrad);
            p.setPen(QPen(dark ? QColor(255, 255, 255, 72) : QColor(255, 255, 255, 195), 1.1));
            p.drawRoundedRect(glassRect, 20, 20);

            // Subtle inner specular sheen along the upper rim for frosted glass depth
            const QRectF innerRect = glassRect.adjusted(1.0, 1.0, -1.0, -1.0);
            QLinearGradient rimGrad(innerRect.topLeft(), innerRect.bottomLeft());
            rimGrad.setColorAt(0.0, QColor(255, 255, 255, dark ? 42 : 120));
            rimGrad.setColorAt(0.45, QColor(255, 255, 255, 0));
            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(QBrush(rimGrad), 1.0));
            p.drawRoundedRect(innerRect, 19, 19);
        } else {
            const QRectF barRect(rect());
            QLinearGradient glassGrad(barRect.topLeft(), barRect.bottomLeft());
            if (dark) {
                glassGrad.setColorAt(0.0, QColor(42, 46, 54, 136));
                glassGrad.setColorAt(1.0, QColor(28, 31, 38, 112));
            } else {
                glassGrad.setColorAt(0.0, QColor(252, 253, 255, 124));
                glassGrad.setColorAt(1.0, QColor(238, 242, 248, 96));
            }
            p.setPen(Qt::NoPen);
            p.setBrush(glassGrad);
            p.drawRect(barRect);

            // Crisp frosted glass bottom hairline
            p.setPen(QPen(dark ? QColor(255, 255, 255, 48) : QColor(255, 255, 255, 165), 1.0));
            p.drawLine(QPointF(0, barRect.bottom() - 0.5), QPointF(barRect.right(), barRect.bottom() - 0.5));
        }
        return;
    }

    const int baseAlpha = qBound(75, int(m_transparency * 0.72), 145);
    const QRectF panelRect(opt.rect);
    QLinearGradient glassGrad(panelRect.topLeft(), panelRect.bottomLeft());
    if (dark) {
        glassGrad.setColorAt(0.0, QColor(46, 50, 58, qMin(255, baseAlpha + 16)));
        glassGrad.setColorAt(1.0, QColor(28, 31, 38, baseAlpha));
    } else {
        glassGrad.setColorAt(0.0, QColor(252, 253, 255, qMin(255, baseAlpha + 18)));
        glassGrad.setColorAt(1.0, QColor(236, 241, 248, qMax(60, baseAlpha - 14)));
    }
    p.setPen(Qt::NoPen);
    p.setBrush(glassGrad);
    p.drawRect(panelRect);

    // Subtle frosted glass edge highlight along the inner boundary facing the desktop
    p.setPen(QPen(dark ? QColor(255, 255, 255, 52) : QColor(255, 255, 255, 175), 1.0));
    switch (m_position) {
    case IUKUIPanel::PositionBottom:
        p.drawLine(QPointF(0, 0.5), QPointF(panelRect.right(), 0.5));
        break;
    case IUKUIPanel::PositionTop:
        p.drawLine(QPointF(0, panelRect.bottom() - 0.5), QPointF(panelRect.right(), panelRect.bottom() - 0.5));
        break;
    case IUKUIPanel::PositionLeft:
        p.drawLine(QPointF(panelRect.right() - 0.5, 0), QPointF(panelRect.right() - 0.5, panelRect.bottom()));
        break;
    case IUKUIPanel::PositionRight:
        p.drawLine(QPointF(0.5, 0), QPointF(0.5, panelRect.bottom()));
        break;
    }
}

void UKUIPanel::showPopupMenu()
{
    m_menu = new ContextMenu(this);
    m_menu->setAttribute(Qt::WA_DeleteOnClose);

    if (qEnvironmentVariableIsSet("UKUI_PANEL_DUAL_PREVIEW")) {
        UKUIPanel *dock = nullptr;
        for (auto *widget : QApplication::topLevelWidgets()) {
            auto *panel = qobject_cast<UKUIPanel *>(widget);
            if (panel && panel->m_configGroup == QStringLiteral("dock")) {
                dock = panel;
                break;
            }
        }
        if (dock) {
            QAction *before = m_menu->actions().isEmpty() ? nullptr : m_menu->actions().first();
            if (qEnvironmentVariableIsSet("UKUI_PANEL_DOCK_SESSION")) {
                auto *modes = new QActionGroup(m_menu);
                modes->setExclusive(true);
                auto *fixed = new QAction(QStringLiteral("固定 Dock"), modes);
                fixed->setCheckable(true);
                fixed->setChecked(!dock->m_hidable);
                connect(fixed, &QAction::triggered, dock, [dock] { dock->setHidable(false, true); });
                m_menu->insertAction(before, fixed);
                auto *automatic = new QAction(QStringLiteral("自动隐藏 Dock"), modes);
                automatic->setCheckable(true);
                automatic->setChecked(dock->m_hidable);
                connect(automatic, &QAction::triggered, dock, [dock] { dock->setHidable(true, true); });
                m_menu->insertAction(before, automatic);
            }
            auto *bounceAct = new QAction(QStringLiteral("新消息图标跳动"), m_menu);
            bounceAct->setCheckable(true);
            bounceAct->setChecked(dock->m_dockBounceOnMessage);
            connect(bounceAct, &QAction::toggled, dock, [dock](bool on) {
                dock->m_dockBounceOnMessage = on;
                dock->m_settings->setValue(dock->m_configGroup + QStringLiteral("/bounce-on-message"), on);
                dock->m_settings->sync();
                qApp->setProperty("dockBounceOnMessage", on);
                for (auto *widget : QApplication::topLevelWidgets()) {
                    const auto taskbars = widget->findChildren<QObject *>(QStringLiteral("UKUITaskBar"));
                    for (QObject *tb : taskbars) {
                        QMetaObject::invokeMethod(tb, "setDockBounceEnabled", Qt::QueuedConnection, Q_ARG(bool, on));
                    }
                }
            });
            m_menu->insertAction(before, bounceAct);
            m_menu->insertSeparator(before);
        }
    }

    if (qEnvironmentVariableIsSet("UKUI_PANEL_DUAL_PREVIEW")) {
        UKUIPanel *statusPanel = nullptr;
        for (auto *widget : QApplication::topLevelWidgets()) {
            auto *panel = qobject_cast<UKUIPanel *>(widget);
            if (panel && panel->m_configGroup == QStringLiteral("status")) {
                statusPanel = panel;
                break;
            }
        }
        if (statusPanel && statusPanel->m_statusWidgets) {
            QAction *before = m_menu->actions().isEmpty() ? nullptr : m_menu->actions().first();
            auto *subMenu = new QMenu(QStringLiteral("顶栏小组件"), m_menu);
            auto addToggle = [subMenu, statusPanel](const QString &label, const QString &key, bool checked,
                                                    std::function<void(bool)> setter) {
                auto *act = subMenu->addAction(label);
                act->setCheckable(true);
                act->setChecked(checked);
                connect(act, &QAction::toggled, statusPanel, [statusPanel, key, setter](bool on) {
                    setter(on);
                    statusPanel->m_settings->setValue(QStringLiteral("status/") + key, on);
                    statusPanel->m_settings->sync();
                });
            };
            auto *sw = statusPanel->m_statusWidgets;
            addToggle(QStringLiteral("当前聚焦应用 / 窗口标题"), QStringLiteral("show-active-window"),
                      sw->showActiveWindow(), [sw](bool on) { sw->setShowActiveWindow(on); });
            addToggle(QStringLiteral("系统实时监控"), QStringLiteral("show-sys-monitor"),
                      sw->showSysMonitor(), [sw](bool on) { sw->setShowSysMonitor(on); });
            addToggle(QStringLiteral("一键截图按钮"), QStringLiteral("show-screenshot"),
                      sw->showScreenshot(), [sw](bool on) { sw->setShowScreenshot(on); });
            addToggle(QStringLiteral("专注倒计时 / 番茄钟"), QStringLiteral("show-pomodoro"),
                      sw->showPomodoro(), [sw](bool on) { sw->setShowPomodoro(on); });
            addToggle(QStringLiteral("最近一条剪贴板预览"), QStringLiteral("show-clipboard"),
                      sw->showClipboard(), [sw](bool on) { sw->setShowClipboard(on); });
            subMenu->addSeparator();
            addToggle(QStringLiteral("时间居中显示"), QStringLiteral("center-clock"),
                      statusPanel->m_statusCenterClock, [statusPanel](bool on) {
                          statusPanel->m_statusCenterClock = on;
                          qApp->setProperty("statusCenterClock", on);
                          statusPanel->m_layout->invalidate();
                          statusPanel->realign();
                      });
            addToggle(QStringLiteral("显示农历日期"), QStringLiteral("show-lunar"),
                      statusPanel->m_statusShowLunar, [statusPanel](bool on) {
                          statusPanel->m_statusShowLunar = on;
                          qApp->setProperty("statusShowLunar", on);
                          statusPanel->refreshCalendarPlugin();
                          statusPanel->m_layout->invalidate();
                          statusPanel->realign();
                      });
            m_menu->insertMenu(before, subMenu);
            m_menu->insertSeparator(before);
        }
    }

    if (auto *wsWall = WorkspaceWallpaperManager::instance()) {
        QAction *before = m_menu->actions().isEmpty() ? nullptr : m_menu->actions().first();
        auto *wsWallMenu = new QMenu(QStringLiteral("工作区壁纸"), m_menu);
        wsWall->populateMenu(wsWallMenu);
        m_menu->insertMenu(before, wsWallMenu);
        m_menu->insertSeparator(before);
    }

    m_menu->setGeometry(calculatePopupWindowPos(QCursor::pos(), m_menu->sizeHint()));
    willShowWindow(m_menu);
    m_menu->show();
}

Plugin* UKUIPanel::findPlugin(const IUKUIPanelPlugin* iPlugin) const
{
    const auto plugins = m_plugins->plugins();
    for (auto const & plug : plugins)
        if (plug->iPlugin() == iPlugin)
            return plug;
    return nullptr;
}

QRect UKUIPanel::calculatePopupWindowPos(QPoint const & absolutePos, QSize const & windowSize) const
{
    int x = absolutePos.x(), y = absolutePos.y();

    switch (position())
    {
    case IUKUIPanel::PositionTop:
        y = globalGeometry().bottom();
        break;

    case IUKUIPanel::PositionBottom:
        y = globalGeometry().top() - windowSize.height();
        break;

    case IUKUIPanel::PositionLeft:
        x = globalGeometry().right();
        break;

    case IUKUIPanel::PositionRight:
        x = globalGeometry().left() - windowSize.width();
        break;
    }

    QRect res(QPoint(x, y), windowSize);

    QRect screen = QApplication::desktop()->screenGeometry(this);
    // NOTE: We cannot use AvailableGeometry() which returns the work area here because when in a
    // multihead setup with different resolutions. In this case, the size of the work area is limited
    // by the smallest monitor and may be much smaller than the current screen and we will place the
    // menu at the wrong place. This is very bad for UX. So let's use the full size of the screen.
    if (res.right() > screen.right())
        res.moveRight(screen.right());

    if (res.bottom() > screen.bottom())
        res.moveBottom(screen.bottom());

    if (res.left() < screen.left())
        res.moveLeft(screen.left());

    if (res.top() < screen.top())
        res.moveTop(screen.top());

    return res;
}

QRect UKUIPanel::calculatePopupWindowPos(const IUKUIPanelPlugin *plugin, const QSize &windowSize) const
{
    Plugin *panel_plugin = findPlugin(plugin);
    if (nullptr == panel_plugin) {
        qWarning() << Q_FUNC_INFO << "Wrong logic? Unable to find Plugin* for" << plugin << "known plugins follow...";
        const auto plugins = m_plugins->plugins();
        for (auto const & plug : plugins)
            qWarning() << plug->iPlugin() << plug;

        return QRect();
    }

    // Note: assuming there are not contentMargins around the "BackgroundWidget" (UKUIPanelWidget)
    return calculatePopupWindowPos(globalGeometry().topLeft() + panel_plugin->geometry().topLeft(), windowSize);
}


void UKUIPanel::willShowWindow(QWidget * w)
{
    m_standaloneWindows->observeWindow(w);
}

void UKUIPanel::pluginFlagsChanged(const IUKUIPanelPlugin * /*plugin*/)
{
    m_layout->rebuild();
}

void UKUIPanel::pluginMoved(Plugin * plug)
{
    //get new position of the moved plugin
    bool found{false};
    QString plug_is_before;
    for (int i=0; i<m_layout->count(); ++i) {
        Plugin *plugin = qobject_cast<Plugin*>(m_layout->itemAt(i)->widget());
        if (plugin) {
            if (found) {
                //we found our plugin in previous cycle -> is before this (or empty as last)
                plug_is_before = plugin->settingsGroup();
                break;
            } else {
                found = (plug == plugin);
            }
        }
    }
    m_plugins->movePlugin(plug, plug_is_before);
}


void UKUIPanel::animateDockSlide(bool hide)
{
    const int fullHeight = panelSize() + 12;
    const int currentHeight = qBound(PANEL_HIDE_SIZE, height(), fullHeight);
    if (!m_dockSlideAnimation) {
        m_dockSlideAnimation = new QVariantAnimation(this);
        connect(m_dockSlideAnimation, &QVariantAnimation::valueChanged, this, [this](const QVariant &value) {
            m_dockSlideHeight = value.toInt();
            setPanelGeometry();
            update();
        });
        connect(m_dockSlideAnimation, &QVariantAnimation::finished, this, [this] {
            m_dockSlideHeight = m_hidden ? PANEL_HIDE_SIZE : panelSize() + 12;
            realign();
        });
    }
    m_dockSlideAnimation->stop();
    m_dockSlideHeight = currentHeight;
    const int targetHeight = hide ? PANEL_HIDE_SIZE : fullHeight;
    m_dockSlideAnimation->setDuration(qMax(60, 240 * qAbs(targetHeight - currentHeight) / (fullHeight - PANEL_HIDE_SIZE)));
    m_dockSlideAnimation->setEasingCurve(hide ? QEasingCurve::InCubic : QEasingCurve::OutCubic);
    m_dockSlideAnimation->setStartValue(currentHeight);
    m_dockSlideAnimation->setEndValue(targetHeight);
    m_dockSlideAnimation->start();
}

void UKUIPanel::setDockPreviewVisible(bool visible)
{
    if (m_configGroup != QStringLiteral("dock"))
        return;
    m_dockPreviewVisible = visible;
    if (visible)
        showPanel(true);
    else
        hidePanel();
}

void UKUIPanel::showPanel(bool /* animate */)
{
    if (m_hidable)  {
        m_hideTimer.stop();
        if (m_hidden) {
            m_hidden = false;
            if (qEnvironmentVariableIsSet("UKUI_PANEL_DOCK_SESSION") && m_configGroup == QStringLiteral("dock"))
                animateDockSlide(false);
            else
                realign();
        }
    }
}

void UKUIPanel::hidePanel()
{
    if (m_hidable && !m_hidden && !m_dockPreviewVisible
            && !m_standaloneWindows->isAnyWindowShown()
            )
        m_hideTimer.start();
}

void UKUIPanel::hidePanelWork()
{
    const QRect currentGeometry = qEnvironmentVariableIsSet("UKUI_PANEL_DOCK_SESSION")
        ? globalGeometry() : geometry();
    const bool pointerInside = qEnvironmentVariableIsSet("UKUI_PANEL_DOCK_SESSION")
        ? underMouse() : currentGeometry.contains(QCursor::pos());
    if (!m_hidable || m_hidden || pointerInside || m_dockPreviewVisible
        || m_standaloneWindows->isAnyWindowShown())
        return;

    m_hidden = true;
    if (qEnvironmentVariableIsSet("UKUI_PANEL_DOCK_SESSION") && m_configGroup == QStringLiteral("dock"))
        animateDockSlide(true);
    else
        realign();
    if (m_secondaryOutput.isEmpty() && !qEnvironmentVariableIsSet("UKUI_PANEL_PREVIEW")) {
        const auto message = QDBusMessage::createSignal("/panel", "org.ukui.panel.settings", "PanelHided");
        QDBusConnection::sessionBus().send(message);
    }
}

void UKUIPanel::setHidable(bool hidable, bool save)
{
    if (m_hidable == hidable)
        return;

    m_hidable = hidable;
    m_hideTimer.stop();
    m_showDelayTimer.stop();
    m_hidden = false;

    const bool formalDock = qEnvironmentVariableIsSet("UKUI_PANEL_DOCK_SESSION") &&
                            m_configGroup == QStringLiteral("dock");
    if (formalDock) {
        if (m_dockSlideAnimation)
            m_dockSlideAnimation->stop();
        m_dockSlideHeight = panelSize() + 12;
        m_reserveSpace = !hidable;
        if (save) {
            m_settings->setValue(m_configGroup + QStringLiteral("/auto-hide"), hidable);
            m_settings->sync();
        }
    } else if (save) {
        saveSettings(true);
    }

    realign();
    if (m_hidable)
        hidePanel();
}

void UKUIPanel::setVisibleMargin(bool visibleMargin, bool save)
{
    if (m_visibleMargin == visibleMargin)
        return;

    m_visibleMargin = visibleMargin;

    if (save)
        saveSettings(true);

    realign();
}

void UKUIPanel::setAnimationTime(int animationTime, bool save)
{
    if (m_animationTime == animationTime)
        return;

    m_animationTime = animationTime;

    if (save)
        saveSettings(true);
}

void UKUIPanel::setShowDelay(int showDelay, bool save)
{
    if (m_showDelayTimer.interval() == showDelay)
        return;

    m_showDelayTimer.setInterval(showDelay);

    if (save)
        saveSettings(true);
}

bool UKUIPanel::isPluginSingletonAndRunnig(QString const & pluginId) const
{
    Plugin const * plugin = m_plugins->pluginByID(pluginId);
    if (nullptr == plugin)
        return false;
    else
        return plugin->iPlugin()->flags().testFlag(IUKUIPanelPlugin::SingleInstance);
}

void UKUIPanel::initStatusBarWidgets()
{
    if (m_statusWidgets)
        return;

    m_statusCenterClock = m_settings->value(QStringLiteral("status/center-clock"), true).toBool();
    m_statusShowLunar = m_settings->value(QStringLiteral("status/show-lunar"), true).toBool();
    qApp->setProperty("statusCenterClock", m_statusCenterClock);
    qApp->setProperty("statusShowLunar", m_statusShowLunar);

    m_statusWidgets = new StatusBarWidgets(UKUIPanelWidget);
    m_statusWidgets->setShowActiveWindow(m_settings->value(QStringLiteral("status/show-active-window"), true).toBool());
    m_statusWidgets->setShowSysMonitor(m_settings->value(QStringLiteral("status/show-sys-monitor"), true).toBool());
    m_statusWidgets->setShowScreenshot(m_settings->value(QStringLiteral("status/show-screenshot"), true).toBool());
    m_statusWidgets->setShowPomodoro(m_settings->value(QStringLiteral("status/show-pomodoro"), true).toBool());
    m_statusWidgets->setShowClipboard(m_settings->value(QStringLiteral("status/show-clipboard"), true).toBool());
    connect(m_statusWidgets, &StatusBarWidgets::layoutUpdated, this, &UKUIPanel::updateStatusBarWidgetsGeometry);

    QTimer::singleShot(0, this, [this] {
        refreshCalendarPlugin();
        m_layout->invalidate();
        updateStatusBarWidgetsGeometry();
    });
}

void UKUIPanel::refreshCalendarPlugin()
{
    if (!m_plugins)
        return;
    if (auto *cal = m_plugins->pluginByName(QStringLiteral("calendar"))) {
        cal->realign();
        if (auto *w = cal->widget()) {
            const auto buttons = w->findChildren<QPushButton *>();
            for (auto *btn : buttons) {
                QMetaObject::invokeMethod(btn, "updateBtnText", Qt::DirectConnection, Q_ARG(QString, QString()));
            }
        }
    }
}

void UKUIPanel::updateStatusBarWidgetsGeometry()
{
    if (!m_statusWidgets || !UKUIPanelWidget)
        return;
    if (!m_statusWidgets->hasAnyVisible()) {
        m_statusWidgets->hide();
        return;
    }

    int leftEdge = 56;
    int rightLimit = UKUIPanelWidget->width() - 16;

    if (m_plugins) {
        if (auto *start = m_plugins->pluginByName(QStringLiteral("startbar"))) {
            if (start->width() > 0)
                leftEdge = start->geometry().right() + 10;
        }
        if (auto *cal = m_plugins->pluginByName(QStringLiteral("calendar"))) {
            if (cal->width() > 0 && cal->geometry().left() > leftEdge)
                rightLimit = qMin(rightLimit, cal->geometry().left() - 12);
        }
        if (auto *tray = m_plugins->pluginByName(QStringLiteral("statusnotifier"))) {
            if (tray->width() > 0 && tray->geometry().left() > leftEdge)
                rightLimit = qMin(rightLimit, tray->geometry().left() - 12);
        }
    }

    const int availW = qMax(0, rightLimit - leftEdge);
    const int prefW = m_statusWidgets->sizeHint().width();
    const int finalW = qMin(prefW, availW);
    const int h = UKUIPanelWidget->height();
    m_statusWidgets->setGeometry(leftEdge, 0, finalW, h);
    m_statusWidgets->show();
    m_statusWidgets->raise();
}

void UKUIPanel::connectToServer(){
    m_cloudInterface = new QDBusInterface("org.kylinssoclient.dbus",
                                          "/org/kylinssoclient/path",
                                          "org.freedesktop.kylinssoclient.interface",
                                          QDBusConnection::sessionBus());
    if (!m_cloudInterface->isValid()) {
        qDebug() << "fail to connect to service";
        qDebug() << qPrintable(QDBusConnection::systemBus().lastError().message());
        return;
    }
//    QDBusConnection::sessionBus().connect(cloudInterface, SIGNAL(shortcutChanged()), this, SLOT(shortcutChangedSlot()));
    QDBusConnection::sessionBus().connect(QString(), QString("/org/kylinssoclient/path"), QString("org.freedesktop.kylinssoclient.interface"), "keyChanged", this, SLOT(keyChangedSlot(QString)));
    // 将以后所有DBus调用的超时设置为 milliseconds
    m_cloudInterface->setTimeout(1000);
}

void UKUIPanel::keyChangedSlot(const QString &key) {
    if(key == "ukui-panel") {
        m_settings->beginGroup(m_configGroup);
        m_settings->sync();
        if (m_gsettingsKeys.contains(LOCK_PANEL_KEY)) {
            m_lockPanel = m_gsettings->get(LOCK_PANEL_KEY).toBool();
        } else {
            m_lockPanel = false;
        }
        m_settings->endGroup();
    }
}

/////////////////////////////////////////////////////////////////////////////////
/// \brief UKUIPanel::areaDivid
/// \param globalpos
/// \return
/// 以下所有函数均为任务栏拖拽相关（位置、大小）
/////////////////////////////////////////////////////////////////////////////////

IUKUIPanel::Position UKUIPanel::areaDivid(QPoint globalpos) {
    int x = globalpos.rx();
    int y = globalpos.ry();
    if (m_primaryScreenGeometry.isEmpty())
        return m_position;

    const int x_0 = m_primaryScreenGeometry.x();
    const int y_0 = m_primaryScreenGeometry.y();
    const float W = m_primaryScreenGeometry.width();
    const float H = m_primaryScreenGeometry.height();
    const float slope = H / W;
    if ((x - x_0 < 100 || x -x_0 > W - 100) && (y - y_0 > H - 100 || y - y_0 < 100)) return m_position;
    if ((y - y_0) > (int)((x - x_0) * slope) && (y - y_0) > (int)(H - (x - x_0) * slope)) return PositionBottom;
    if ((y - y_0) > (int)((x - x_0) * slope) && (y - y_0) < (int)(H - (x - x_0) * slope)) return PositionLeft;
    if ((y - y_0) < (int)((x - x_0) * slope) && (y - y_0) < (int)(H - (x - x_0) * slope)) return PositionTop;
    if ((y - y_0) < (int)((x - x_0) * slope) && (y - y_0) > (int)(H - (x - x_0) * slope)) return PositionRight;
    return m_position;
}


void UKUIPanel::mousePressEvent(QMouseEvent *event) {
    setCursor(Qt::DragMoveCursor);
}

void UKUIPanel::mouseMoveEvent(QMouseEvent* event)
{
    if (m_lockPanel) return;
    if (m_moveLock == -1) {
        if (event->pos().ry() < 10) m_moveLock = 0;
        else m_moveLock = 1;
    }
    if (!m_moveLock) {
        int panel_h = QApplication::screens().at(0)->size().height() - event->globalPos().ry();
        int icon_size = panel_h*0.695652174;
        setCursor(Qt::SizeVerCursor);
        if (panel_h <= PANEL_SIZE_LARGE && panel_h >= PANEL_SIZE_SMALL) {
            setPanelSize(panel_h, true);
            setIconSize(icon_size, true);
            if (m_gsettingsKeys.contains(PANEL_SIZE_KEY) && m_gsettingsKeys.contains(ICON_SIZE_KEY)) {
                m_gsettings->set(PANEL_SIZE_KEY, panel_h);
                m_gsettings->set(ICON_SIZE_KEY, icon_size);
            }
        }
        return;
    }
    setCursor(Qt::SizeAllCursor);
    IUKUIPanel::Position currentpos = areaDivid(event->globalPos());
    if (m_oldPos != currentpos) {
        setPosition(0,currentpos,true);
        m_oldPos = currentpos;
    }
}

void UKUIPanel::mouseReleaseEvent(QMouseEvent* event)
{
    setCursor(Qt::ArrowCursor);
    realign();
    emit realigned();
    m_moveLock = -1;
}


