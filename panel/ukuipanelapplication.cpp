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


#include <signal.h>

#include "ukuipanelapplication.h"
#include "ukuipanelapplication_p.h"
#include "ukuipanel.h"
//#include <UKUi/Settings>
#include "common/ukuisettings.h"
#include <QtDebug>
#include <QUuid>
#include <QScreen>
#include <QGSettings>
#include <QWindow>
#include <KWindowEffects>
#include <KWindowSystem>
#include <KWindowInfo>
#include <KWayland/Client/connection_thread.h>
#include <KWayland/Client/registry.h>
#include <KWayland/Client/plasmawindowmanagement.h>
#include <QDesktopWidget>
#include "windowmanager/windowmanager.h"
#include <QCommandLineParser>
#include <QFile>

namespace { volatile sig_atomic_t terminationRequested = 0; }

#define CONFIG_FILE_BACKUP     "/usr/share/ukui/panel.conf"
#define CONFIG_FILE_LOCAL      ".config/ukui/panel.conf"

UKUIPanelApplicationPrivate::UKUIPanelApplicationPrivate(UKUIPanelApplication *q)
    : mSettings(0),
      q_ptr(q)
{
}


UKUIPanelApplication::UKUIPanelApplication(int& argc, char** argv)
    : QApplication(argc, argv, true),
    d_ptr(new UKUIPanelApplicationPrivate(this))

{
    translator();
    // bind to SIGTERM siganl to exit with code 15
    signal(SIGTERM, sigtermHandler);
    auto *terminationTimer = new QTimer(this);
    connect(terminationTimer, &QTimer::timeout, this, [] {
        if (terminationRequested)
            QCoreApplication::quit();
    });
    terminationTimer->start(80);

    Q_D(UKUIPanelApplication);

    QCoreApplication::setApplicationName(QLatin1String("ukui-panel"));
    const QString VERINFO = QStringLiteral(UKUI_PANEL_VERSION
                                           "\nlibukui   " ""
                                           "\nQt        " QT_VERSION_STR);

    QCoreApplication::setApplicationVersion(VERINFO);

    QCommandLineParser parser;
    parser.setApplicationDescription(QLatin1String("UKUi Panel"));
    parser.addHelpOption();
    parser.addVersionOption();

    //添加其他参数
    QCommandLineOption configFileOption(QStringList()
            << QLatin1String("c") << QLatin1String("config") << QLatin1String("configfile"),
            QCoreApplication::translate("main", "Use alternate configuration file."),
            QCoreApplication::translate("main", "Configuration file"));
    parser.addOption(configFileOption);

    QCommandLineOption panelResetOption(QStringList()
            << QLatin1String("r") << QLatin1String("reset") << QLatin1String("panel reset"),
            QCoreApplication::translate("main", "ukui-panel set mode "),
            QCoreApplication::translate("main", "panel set option"));
    parser.addOption(panelResetOption);

    parser.process(*this);

    const QString configFile = parser.value(configFileOption);
    if (configFile.isEmpty())
    {
        QString defaultConf = QString(PLUGIN_DESKTOPS_DIR)+"/../";
        QString loaclCong = QString(qgetenv("HOME"))+"/.config/ukui/";
        QFile file(loaclCong+"panel.conf");
        if(!file.exists()){
            copyFileToPath(defaultConf,loaclCong,"panel.conf",false);
//            QFile::copy(CONFIG_FILE_BACKUP,QString(qgetenv("HOME"))+CONFIG_FILE_LOCAL);
        }
        d->mSettings = new UKUi::Settings(QLatin1String("panel"), this);
        if(!d->mSettings->contains("plugins")){
            QFile::remove(QString(qgetenv("HOME"))+CONFIG_FILE_LOCAL);
            QFile::copy(CONFIG_FILE_BACKUP,QString(qgetenv("HOME"))+CONFIG_FILE_LOCAL);
            d->mSettings = new UKUi::Settings(QLatin1String("panel"), this);
        }
    }
    else
    {
        qDebug()<<"configFile.is not Empty"<<endl;
        qputenv("UKUI_PANEL_CONFIG_FILE", QFile::encodeName(configFile));
        d->mSettings = new UKUi::Settings(configFile, QSettings::IniFormat, this);
    }

    const QString panelReset = parser.value(panelResetOption);
    if(panelReset.isEmpty()){qDebug()<<"ukui-panel --reset";}
    if(panelReset == "reset"){system("rm $HOME/.config/ukui/panel.conf");}
    if(panelReset == "replace"){qDebug()<<"ukui-panel --replace";}
    if(panelReset == "calendar-new"){system("/usr/share/ukui/ukui-panel/ukui-panel-config.sh calendar new && killall ukui-panel");}
    if(panelReset == "calendar-old"){system("/usr/share/ukui/ukui-panel/ukui-panel-config.sh calendar old && killall ukui-panel");}
    connect(this, &QCoreApplication::aboutToQuit, this, &UKUIPanelApplication::cleanup);


    QStringList panels = d->mSettings->value("panels").toStringList();

    // WARNING: Giving a separate icon theme to the panel is wrong and has side effects.
    // However, it is optional and can be used as the last resort for avoiding a low
    // contrast in the case of symbolic SVG icons. (The correct way of doing that is
    // using a Qt widget style that can assign a separate theme/QPalette to the panel.)
    m_globalIconTheme = QIcon::themeName();
    const QString iconTheme = d->mSettings->value("iconTheme").toString();
    if (!iconTheme.isEmpty())
        QIcon::setThemeName(iconTheme);

    if (panels.isEmpty())
        panels << "panel1";

    // Leave explicitly configured panels intact. The common single-panel
    // configuration follows the system setting and mirrors across outputs.
    if (qEnvironmentVariableIsSet("UKUI_PANEL_DUAL_PREVIEW") &&
        qgetenv("GSETTINGS_BACKEND") == "memory" &&
        QGSettings::isSchemaInstalled("org.ukui.panel.settings")) {
        QGSettings previewSettings("org.ukui.panel.settings");
        previewSettings.set("panelsize", 72);
        previewSettings.set("iconsize", 44);
        previewSettings.set("taskbarbtnspan", 1);
        previewSettings.set("groupingenable", true);
        previewSettings.set("showtaskview", false);
        previewSettings.set("lockpanel", true);
    }
    for (const auto &name : qAsConst(panels))
        addPanel(name);
    if (panels.size() == 1 && QGSettings::isSchemaInstalled("org.ukui.panel.settings")) {
        m_primaryPanelGroup = panels.first();
        m_panelSettings = new QGSettings("org.ukui.panel.settings", QByteArray(), this);
        connect(m_panelSettings, &QGSettings::changed, this, [this](const QString &key) {
            if (key == "showpanelonallscreen")
                syncSecondaryPanels();
        });
        connect(this, &QGuiApplication::screenAdded, this, &UKUIPanelApplication::syncSecondaryPanels, Qt::QueuedConnection);
        connect(this, &QGuiApplication::screenRemoved, this, &UKUIPanelApplication::syncSecondaryPanels, Qt::QueuedConnection);
        connect(this, &QGuiApplication::primaryScreenChanged, this, &UKUIPanelApplication::syncSecondaryPanels, Qt::QueuedConnection);
        syncSecondaryPanels();
    }
    setupFullscreenTracking();
}

UKUIPanelApplication::~UKUIPanelApplication()
{
    delete d_ptr;
}

void UKUIPanelApplication::cleanup()
{
    qDeleteAll(m_panels);
    m_panels.clear();
    m_secondaryPanels.clear();
}


UKUIPanel* UKUIPanelApplication::addPanel(const QString &name, const QString &secondaryOutput)
{
    Q_D(UKUIPanelApplication);

    UKUIPanel *panel = new UKUIPanel(name, d->mSettings, secondaryOutput);
    if (!(qEnvironmentVariableIsSet("UKUI_PANEL_DUAL_PREVIEW") && name == QStringLiteral("dock")))
        KWindowEffects::enableBlurBehind(panel->winId(),true);
    m_panels << panel;

    // reemit signals
    connect(panel, &UKUIPanel::pluginAdded, this, &UKUIPanelApplication::pluginAdded);
    connect(panel, &UKUIPanel::pluginRemoved, this, &UKUIPanelApplication::pluginRemoved);

    if (m_fullscreenUpdate.isSingleShot())
        m_fullscreenUpdate.start();
    return panel;
}

void UKUIPanelApplication::syncSecondaryPanels()
{
    if (m_panels.isEmpty() || !m_panelSettings)
        return;

    QStringList requested;
    if (m_panelSettings->get("showpanelonallscreen").toBool()) {
        const auto primary = m_panels.first()->targetScreen();
        for (auto *screen : screens()) {
            if (screen != primary)
                requested << screen->name();
        }
    }

    for (const auto &output : m_secondaryPanels.keys()) {
        if (!requested.contains(output)) {
            auto *panel = m_secondaryPanels.take(output);
            m_panels.removeOne(panel);
            delete panel;
        }
    }
    for (const auto &output : qAsConst(requested)) {
        if (!m_secondaryPanels.contains(output))
            m_secondaryPanels.insert(output, addPanel(m_primaryPanelGroup, output));
    }
}

void UKUIPanelApplication::setupFullscreenTracking()
{
    m_fullscreenUpdate.setSingleShot(true);
    m_fullscreenUpdate.setInterval(0);
    connect(&m_fullscreenUpdate, &QTimer::timeout, this, &UKUIPanelApplication::updateFullscreenPanels);
    const auto scheduleUpdate = [this] { m_fullscreenUpdate.start(); };
    connect(this, &QGuiApplication::primaryScreenChanged, this, scheduleUpdate);
    connect(this, &QGuiApplication::screenAdded, this, scheduleUpdate);
    connect(this, &QGuiApplication::screenRemoved, this, scheduleUpdate);
    connect(desktop(), &QDesktopWidget::resized, this, scheduleUpdate);

    if (platformName().startsWith(QLatin1String("wayland"), Qt::CaseInsensitive)) {
        using namespace KWayland::Client;
        auto *connection = ConnectionThread::fromApplication(this);
        if (!connection)
            return;
        auto *registry = new Registry(this);
        connect(registry, &Registry::plasmaWindowManagementAnnounced, this,
                [this, registry, scheduleUpdate](quint32 name, quint32 version) {
            m_windowManagement = registry->createPlasmaWindowManagement(name, version, this);
            connect(m_windowManagement, &PlasmaWindowManagement::activeWindowChanged, this, scheduleUpdate);
            connect(m_windowManagement, &PlasmaWindowManagement::showingDesktopChanged, this, scheduleUpdate);
            connect(m_windowManagement, &PlasmaWindowManagement::windowCreated, this,
                    [this, scheduleUpdate](PlasmaWindow *window) {
                connect(window, &PlasmaWindow::activeChanged, this, scheduleUpdate);
                connect(window, &PlasmaWindow::fullscreenChanged, this, scheduleUpdate);
                connect(window, &PlasmaWindow::geometryChanged, this, scheduleUpdate);
                connect(window, &PlasmaWindow::minimizedChanged, this, scheduleUpdate);
                connect(window, &PlasmaWindow::unmapped, this, scheduleUpdate);
                scheduleUpdate();
            });
            scheduleUpdate();
        });
        registry->create(connection->display());
        registry->setup();
    } else if (platformName() == QLatin1String("xcb")) {
        auto *wm = kdk::WindowManager::self();
        connect(wm, &kdk::WindowManager::activeWindowChanged, this, scheduleUpdate);
        connect(wm, &kdk::WindowManager::windowChanged, this, scheduleUpdate);
        connect(wm, &kdk::WindowManager::windowRemoved, this, scheduleUpdate);
        connect(wm, &kdk::WindowManager::currentDesktopChanged, this, scheduleUpdate);
        connect(wm, &kdk::WindowManager::isShowingDesktopChanged, this, scheduleUpdate);
    }
    scheduleUpdate();
}

QVariantMap UKUIPanelApplication::waylandWindowInfo(quint32 windowId) const
{
    if (m_windowManagement) {
        for (auto *window : m_windowManagement->windows()) {
            if (window->isValid() && window->internalId() == windowId)
                return {{QStringLiteral("uuid"), QString::fromUtf8(window->uuid())},
                        {QStringLiteral("geometry"), window->geometry()},
                        {QStringLiteral("pid"), window->pid()},
                        {QStringLiteral("minimized"), window->isMinimized()}};
        }
    }
    return {};
}

void UKUIPanelApplication::updateFullscreenPanels()
{
    QRect fullscreenGeometry;
    if (m_windowManagement && !m_windowManagement->isShowingDesktop()) {
        auto *window = m_windowManagement->activeWindow();
        if (window && window->isActive() && window->isFullscreen() && !window->isMinimized())
            fullscreenGeometry = window->geometry();
    } else if (platformName() == QLatin1String("xcb") && !KWindowSystem::showingDesktop()) {
        const WId active = KWindowSystem::activeWindow();
        if (active) {
            KWindowInfo info(active, NET::WMState | NET::WMGeometry | NET::WMDesktop);
            if (info.valid() && info.hasState(NET::FullScreen) && !info.isMinimized()
                    && info.isOnCurrentDesktop())
                fullscreenGeometry = info.geometry();
        }
    }

    // Wayland reports the compositor's global logical window geometry.
    // Pick one output by greatest overlap, even if a fullscreen window straddles outputs.
    QScreen *fullscreenScreen = nullptr;
    qint64 largestArea = 0;
    for (auto *screen : screens()) {
        const QRect overlap = fullscreenGeometry.intersected(screen->geometry());
        const qint64 area = qint64(overlap.width()) * overlap.height();
        if (!overlap.isEmpty() && area > largestArea) {
            fullscreenScreen = screen;
            largestArea = area;
        }
    }
    for (auto *panel : qAsConst(m_panels))
        panel->setFullscreenHidden(fullscreenScreen && panel->targetScreen() == fullscreenScreen);
}

bool UKUIPanelApplication::isPluginSingletonAndRunnig(QString const & pluginId) const
{
    for (auto const & panel : m_panels)
        if (panel->isPluginSingletonAndRunnig(pluginId))
            return true;

    return false;
}

void UKUIPanelApplication::sigtermHandler(int signo)
{
    Q_UNUSED(signo);
    terminationRequested = 1;
}

void UKUIPanelApplication::translator()
{
    QTranslator *translator = new QTranslator(this);
    translator->load(QLocale(), "panel", "_", PANEL_TRANSLATION_DIR);
    QCoreApplication::installTranslator(translator);
}

bool UKUIPanelApplication::copyFileToPath(QString sourceDir ,QString toDir, QString fileName, bool coverFileIfExist)
{
    if (sourceDir == toDir){
        return true;
    }
    if (!QFile::exists(sourceDir+fileName)){
        return false;
    }
    QDir *createDir = new QDir;
    bool dirExist = createDir->exists(toDir);
    if(!dirExist)
        createDir->mkdir(toDir);
    QFile *createFile = new QFile;
    bool fileExist = createFile->exists(toDir+fileName);
    if (fileExist){
        if(coverFileIfExist){
            createFile->remove(toDir+fileName);
        }
    }//end if
    free(createDir);
    free(createFile);

    if(!QFile::copy(sourceDir+fileName, toDir+fileName))
    {
        return false;
    }
    return true;
}
