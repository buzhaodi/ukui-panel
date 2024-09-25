/*
 * Copyright (C) 2024, KylinSoft Co., Ltd.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 *
 * Authors: hxf <hewenfei@kylinos.cn>
 *          iaom <zhangpengfei@kylinos.cn>
 */

#include "shell.h"
#include "panel.h"
#include "panel-next.h"

#include <QScreen>
#include <QGuiApplication>
#include <config-loader.h>
#include <QDBusInterface>
#include <QDBusReply>
#include <config-loader.h>

#include "panel-top-bar.h"

using namespace UkuiPanel;
static Shell *s_shell = nullptr;

Shell *Shell::self()
{
    if(!s_shell) {
        s_shell = new Shell;
    }
    return s_shell;
}

Shell::Shell(QObject *parent) : QObject(parent)
{
    qRegisterMetaType<QScreen*>();
    m_screenManager = new ScreensManager(this);
    initRemoteConfig();
    initDbus();
    m_config = UkuiQuick::ConfigLoader::getConfig(QStringLiteral("panel"), UkuiQuick::ConfigLoader::Local, QStringLiteral("ukui-panel"));
    if(m_config->getValue(QStringLiteral("currentPanelVersion")).isNull()) {
        m_config->setValue(QStringLiteral("currentPanelVersion"), Version4);
        m_currentVersion = Version4;
    } else {
        m_currentVersion = static_cast<PanelType>(m_config->getValue(QStringLiteral("currentPanelVersion")).toInt());
    }
    connect(m_config, &UkuiQuick::Config::configChanged, this, [&](QString key){
        if(key == "currentPanelVersion") {
            if(m_currentVersion != static_cast<PanelType>(m_config->getValue(QStringLiteral("currentPanelVersion")).toInt())) {
                switchTo(static_cast<PanelType>(m_config->getValue(QStringLiteral("currentPanelVersion")).toInt()));
            }
        }
    });
}

void Shell::start()
{
    switch (m_currentVersion) {
        case Version4:
            startVersion4panel();
            break;
        case Version5:
            startVersion5Panel();
            break;
    }
    m_started = true;
}

void Shell::initRemoteConfig()
{
    m_remoteConfig = new RemoteConfig(this);
    QString display = QCoreApplication::instance()->property("display").toString();
    QUrl address(QStringLiteral("local:ukui-panel-config-")  + QString(qgetenv("USER")) + display);
    m_qroHost.setHostUrl(address);
    qDebug() << "Init remote status object:" << m_qroHost.enableRemoting<RemoteConfigSourceAPI>(m_remoteConfig);
}

void Shell::initDbus()
{
    //dbus
    const QString statusManagerService = "com.kylin.statusmanager.interface";
    QDBusInterface statusManagerDBus(statusManagerService, "/" , statusManagerService,
                                     QDBusConnection::sessionBus(), this);

    if (statusManagerDBus.isValid()) {
        QDBusReply<bool> message = statusManagerDBus.call("get_current_tabletmode");
        if (message.isValid()) {
            m_isTabletMode = message.value();
        }
    }

    onTabletModeChanged(m_isTabletMode);
    //平板模式切换信号
    QDBusConnection::sessionBus().connect(statusManagerService, "/", statusManagerService,
                                          "mode_change_signal", this, SLOT(onTabletModeChanged(bool)));
}

void Shell::onTabletModeChanged(bool isTabletMode)
{
    m_isTabletMode = isTabletMode;
    for (const auto &panel : m_panelsVersion4) {
        panel->setVisible(!m_isTabletMode);
    }
    for (const auto &panel : m_panelsVersion5) {
        panel->setVisible(!m_isTabletMode);
    }
}

void Shell::switchTo(Shell::PanelType type)
{
    if(type == m_currentVersion) {
        return;
    }
    if(m_started) {
        qDeleteAll(m_panelsVersion4);
        m_panelsVersion4.clear();
        qDeleteAll(m_panelsVersion5);
        m_panelsVersion5.clear();
        qDeleteAll(m_panelTopBars);
        m_panelTopBars.clear();
    }
    m_currentVersion = type;
    m_config->setValue(QStringLiteral("currentPanelVersion"), m_currentVersion);
    start();
}

void Shell::startVersion4panel()
{
    qDebug() << "startVersion4panel!";
    Screen *primary = m_screenManager->primaryScreen();
    auto panel = new Panel(primary, "panel0");
    m_panelsVersion4.insert(primary, panel);
    for(Screen * screen : m_screenManager->screens()) {
        if(screen != primary) {
            panel = new Panel(screen, QString("panel%1").arg(m_panelsVersion4.size()));
            m_panelsVersion4.insert(screen, panel);
        }
    }

    connect(m_screenManager, &ScreensManager::screenAdded, this, [&](Screen *screen){
        if(!m_panelsVersion4.contains(screen)) {
            auto panel = new Panel(screen, QString("panel%1").arg(m_panelsVersion4.size()));
            m_panelsVersion4.insert(screen, panel);
        }
    });
    connect(m_screenManager, &ScreensManager::screenRemoved, this, [&](Screen *screen){
        if(m_panelsVersion4.contains(screen)) {
            delete m_panelsVersion4.take(screen);
        }
    });
}

void Shell::startVersion5Panel()
{
    Screen *primary = m_screenManager->primaryScreen();
    m_panelsVersion5.insert(primary, createPanelNext(primary, "panel0"));
    m_panelTopBars.insert(primary, createPanelTopBar(primary, "panelTopBar0"));

    for(Screen * screen : m_screenManager->screens()) {
        if(screen != primary) {
            m_panelsVersion5.insert(screen, createPanelNext(screen, QString("panel%1").arg(m_panelsVersion5.size())));
            m_panelTopBars.insert(screen, createPanelTopBar(screen, QString("panelTopBar%1").arg(m_panelTopBars.size())));
        }
    }

    connect(m_screenManager, &ScreensManager::screenAdded, this, [&](Screen *screen){
        if(!m_panelsVersion5.contains(screen)) {
            m_panelsVersion5.insert(screen, createPanelNext(screen, QString("panel%1").arg(m_panelsVersion5.size())));
            m_panelTopBars.insert(screen, createPanelTopBar(screen, QString("panelTopBar%1").arg(m_panelTopBars.size())));
        }
    });
    connect(m_screenManager, &ScreensManager::screenRemoved, this, [&](Screen *screen){
        if (m_panelsVersion5.contains(screen)) {
            delete m_panelsVersion5.take(screen);
        }
        if (m_panelTopBars.contains(screen)) {
            delete m_panelTopBars.take(screen);
        }
    });
}

PanelNext* Shell::createPanelNext(Screen *screen, const QString& id)
{
    auto panel = new PanelNext(screen, id);
    connect(panel, &PanelNext::islandRemoved, this, &Shell::islandRemovedFromPanel);
    connect(this, &Shell::islandRemovedFromTopBar, panel, &PanelNext::addIsland);
    connect(this, &Shell::islandRemovedFromPanel, panel, &PanelNext::removeIsland);
    return panel;
}

PanelTopBar* Shell::createPanelTopBar(Screen* screen, const QString& id)
{
    auto panelTopBar = new PanelTopBar(screen, id);
    connect(panelTopBar, &PanelTopBar::islandRemoved, this, &Shell::islandRemovedFromTopBar);
    connect(this, &Shell::islandRemovedFromPanel, panelTopBar, &PanelTopBar::addIsland);
    connect(this, &Shell::islandRemovedFromTopBar, panelTopBar, &PanelTopBar::removeIsland);
    return panelTopBar;
}

Shell::PanelType Shell::currentVersion()
{
    return m_currentVersion;
}
