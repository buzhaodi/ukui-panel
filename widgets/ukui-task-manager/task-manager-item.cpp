/*
 *
 *  * Copyright (C) 2023, KylinSoft Co., Ltd.
 *  *
 *  * This program is free software: you can redistribute it and/or modify
 *  * it under the terms of the GNU General Public License as published by
 *  * the Free Software Foundation, either version 3 of the License, or
 *  * (at your option) any later version.
 *  *
 *  * This program is distributed in the hope that it will be useful,
 *  * but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  * GNU General Public License for more details.
 *  *
 *  * You should have received a copy of the GNU General Public License
 *  * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 *  *
 *  * Authors: iaom <zhangpengfei@kylinos.cn>
 *
 */

#include "task-manager-item.h"

#include <XdgDesktopFile>
#include <QDebug>
#include <QMap>
#include <QScreen>
#include <QGuiApplication>
#include "window-manager.h"
#include "ukui-task-manager.h"
#include "utils.h"
using namespace TaskManager;
class TaskManager::TaskManagerItemPrivate
{
public:
    QString m_ID;
    QString m_name;
    QString m_genericName;
    QIcon m_icon;
    QStringList m_winIDs;
    QStringList m_winIDsOnCurrentDesktop;
    QString m_groupLeader;
    QString m_group;
    int m_quickLauncherIndex = -1;
    QString m_display;
    Actions m_actions;
    XdgDesktopFile m_xdf;
    uint m_unreadMessagesNum = 0;
    QStringList m_demandsAttentionWinIDs;
    QMap<QString, QScreen *> m_widToScreen;
    bool m_hasActiveWindow;
};

TaskManagerItem::TaskManagerItem(QObject *parent) : QObject(parent), d(new TaskManagerItemPrivate)
{
}

TaskManagerItem::TaskManagerItem(const QString &appID, QObject *parent): QObject(parent), d(new TaskManagerItemPrivate)
{
    d->m_ID = appID;
    d->m_xdf.load(appID);
}

TaskManagerItem::TaskManagerItem(const QStringList &winIDs, QObject *parent) : QObject(parent), d(new TaskManagerItemPrivate)
{
    d->m_winIDs = winIDs;
}

TaskManagerItem::~TaskManagerItem()
{
    if(d) {
        delete d;
        d = nullptr;
    }
}

const QString &TaskManagerItem::ID() const
{
    return d->m_ID;
}

void TaskManagerItem::setID(const QString &appID)
{
    d->m_ID = appID;
    d->m_xdf.load(appID);
}

bool TaskManagerItem::hasLauncher() const
{
    return d->m_quickLauncherIndex >= 0;
}

void TaskManagerItem::setQuickLauncherIndex(int index)
{
    if(index < 0 && d->m_quickLauncherIndex >= 0) {
        for(Action *action : d->m_actions) {
            if(action->type() == Action::Type::RemoveQuickLauncher) {
                action->disconnect(this);
                action->setType(Action::Type::AddQuickLauncher);
                action->setText(tr("Add launcher to panel"));
                action->setIcon(QIcon::fromTheme("ukui-fixed-symbolic"));
                action->setName("Add launcher");
                connect(action, &Action::actionTriggered, this, [&](const QVariant& param){
                    addQuickLauncherActionActive(param.toInt());
                });
                Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::Actions});
                break;
            }
        }
    } else if(index >= 0 && d->m_quickLauncherIndex < 0) {
        for(Action *action : d->m_actions) {
            if(action->type() == Action::Type::AddQuickLauncher) {
                action->disconnect(this);
                action->setType(Action::Type::RemoveQuickLauncher);
                action->setText(tr("Remove launcher from panel"));
                action->setIcon(QIcon::fromTheme("ukui-unfixed-symbolic"));
                action->setName("Remove launcher");
                connect(action, &Action::actionTriggered, this, &TaskManagerItem::removeQuickLauncherActionActive);
                Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::Actions});
                break;
            }
        }
    }
    d->m_quickLauncherIndex = index;
    Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::QuickLauncherIndex});
}

int TaskManagerItem::quickLauncherIndex() const
{
    return d->m_quickLauncherIndex;
}

const QString &TaskManagerItem::display() const
{
    return d->m_display;
}

const QString &TaskManagerItem::name() const
{
    return d->m_name;
}

const QIcon &TaskManagerItem::icon() const
{
    return d->m_icon;
}

const QString &TaskManagerItem::genericName() const
{
    return d->m_genericName;
}

const QStringList &TaskManagerItem::winIDs() const
{
    return d->m_winIDs;
}

void TaskManagerItem::addWinID(const QString &winId)
{
    if(d->m_winIDs.contains(winId)) {
        return;
    }
    d->m_winIDs.append(winId);
    Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::WinIdList});
    if(WindowManager::isOnCurrentDesktop(winId) || WindowManager::isOnAllDesktops(winId)) {
        if(d->m_winIDsOnCurrentDesktop.isEmpty()) {
            d->m_actions.append(new Action("Exit", tr("Exit"), QIcon::fromTheme("application-exit-symbolic"), Action::Type::Exit));
            connect(d->m_actions.last(), &Action::actionTriggered, this, &TaskManagerItem::exitActionActive);
            Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::Actions});
        }
        d->m_winIDsOnCurrentDesktop.append(winId);
        Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::CurrentDesktopWinIdList, UkuiTaskManager::CurrentWinIdList});
    }
    geometryChanged(winId);
}

void TaskManagerItem::removeWinID(const QString &winID)
{
    if(d->m_winIDs.removeAll(winID)) {
        Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::WinIdList});
    }
    if(d->m_winIDsOnCurrentDesktop.removeAll(winID)) {
        Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::CurrentDesktopWinIdList, UkuiTaskManager::CurrentWinIdList});
        if(d->m_winIDsOnCurrentDesktop.isEmpty()) {
            for(Action *a : d->m_actions) {
                if(a->type() == Action::Type::Exit) {
                    d->m_actions.removeAll(a);
                    delete a;
                    break;
                }
            }
            Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::Actions});
        }
    }
    if(d->m_widToScreen.remove(winID)) {
        Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::WinIdsOnScreens, UkuiTaskManager::CurrentWinIdList});
    }

    if(winID == d->m_groupLeader) {
        //TODO:如果删除的是leader，重新获取icon,name,group
    }
}

void TaskManagerItem::setHasActiveWindow(bool has)
{
    if(d->m_hasActiveWindow != has) {
        d->m_hasActiveWindow = has;
        Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::HasActiveWindow});
    }
}

bool TaskManagerItem::hasActiveWindow()
{
    return d->m_hasActiveWindow;
}

const QString &TaskManagerItem::group() const
{
    return d->m_group;
}

void TaskManagerItem::setGroup(const QString &group)
{
    d->m_group = group;
}

void TaskManagerItem::init()
{
    connect(WindowManager::self(), &WindowManager::currentDesktopChanged, this, &TaskManagerItem::refreshWinIdsOnCurrentDesktop);
    connect(WindowManager::self(), &WindowManager::onAllDesktopsChanged, this, &TaskManagerItem::desktopChanged);
    connect(WindowManager::self(), &WindowManager::windowDesktopChanged, this, &TaskManagerItem::desktopChanged);
    connect(WindowManager::self(), &WindowManager::titleChanged, this, &TaskManagerItem::titleChanged);
    connect(WindowManager::self(), &WindowManager::iconChanged, this, &TaskManagerItem::iconChanged);
    connect(WindowManager::self(), &WindowManager::demandsAttentionChanged, this, &TaskManagerItem::demandsAttentionChanged);
    connect(WindowManager::self(), &WindowManager::windowStateChanged, this, &TaskManagerItem::demandsAttentionChanged);
    connect(WindowManager::self(), &WindowManager::geometryChanged, this, &TaskManagerItem::geometryChanged);
    connect(qApp, &QGuiApplication::screenAdded, this, &TaskManagerItem::refreshWinIdsOnScreens);
    connect(qApp, &QGuiApplication::screenRemoved, this, &TaskManagerItem::refreshWinIdsOnScreens);

    d->m_name = d->m_xdf.localizedValue("Name").toString();
    d->m_icon = d->m_xdf.icon();

    if(!winIDs().isEmpty()) {
        //TODO： 获取groupLeader窗口的图标？
        if(d->m_icon.isNull()) {
            d->m_icon = WindowManager::windowIcon(winIDs().at(0));
        }
        if(d->m_name.isEmpty()) {
            d->m_name = WindowManager::windowTitle(winIDs().at(0));
        }
        d->m_group =  WindowManager::windowGroup(winIDs().at(0));
        refreshWinIdsOnCurrentDesktop();
        refreshWinIdsOnScreens();
    }

    //添加Action
    if(d->m_xdf.isValid()) {
        d->m_actions.append(new Action(d->m_xdf.name(), d->m_xdf.name(), d->m_xdf.icon(), Action::Type::NewInstance));
        connect(d->m_actions.last(), &Action::actionTriggered, this, &TaskManagerItem::newInstanceActionActive);

    }
    for(const QString &action : d->m_xdf.actions()) {
        auto a = new Action(action, d->m_xdf.actionName(action), d->m_xdf.actionIcon(action), Action::Type::DesktopAction, action);
        connect(a, &Action::actionTriggered, this, [&](const QVariant& param){
            desktopActionActive(param.toString());
        });
        d->m_actions.append(a);
    }
//    auto *launcher = new Action(this);
    auto *launcher = new Action;
    if(hasLauncher()) {
        launcher->setName("Remove launcher");
        launcher->setText(tr("Remove launcher from panel"));
        launcher->setIcon(QIcon::fromTheme("ukui-unfixed-symbolic"));
        launcher->setType(Action::Type::RemoveQuickLauncher);
        connect(launcher, &Action::actionTriggered, this, &TaskManagerItem::removeQuickLauncherActionActive);
    } else {
        launcher->setName("Add launcher");
        launcher->setText(tr("Add launcher to panel"));
        launcher->setIcon(QIcon::fromTheme("ukui-fixed-symbolic"));
        launcher->setType(Action::Type::AddQuickLauncher);
        connect(launcher, &Action::actionTriggered, this, [&](const QVariant& param){
            addQuickLauncherActionActive(param.toInt());
        });
    }
    d->m_actions.append(launcher);

    if(!currentDesktopWinIDs().isEmpty()) {
        auto a = new Action("Exit", tr("Exit"), QIcon::fromTheme("application-exit-symbolic"), Action::Type::Exit);
        connect(a, &Action::actionTriggered, this, &TaskManagerItem::exitActionActive);
        d->m_actions.append(a);
    }
    Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::Actions,
                                    UkuiTaskManager::Id,
                                    UkuiTaskManager::Icon,
                                    UkuiTaskManager::Name});
}

Actions TaskManagerItem::actions() const
{
    return d->m_actions;
}

QStringList TaskManagerItem::demandsAttentionWinIDs() const
{
    return d->m_demandsAttentionWinIDs;
}

void TaskManagerItem::iconChanged(const QString &windowId)
{
    if(d->m_winIDs.contains(windowId) && !hasLauncher()) {
        d->m_icon = WindowManager::windowIcon(winIDs().at(0));
        if(d->m_icon.isNull()) {
            d->m_icon = d->m_xdf.icon();
        }
        Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::Icon});
    }
}

void TaskManagerItem::titleChanged(const QString &windowId)
{
    if(d->m_winIDs.contains(windowId) && !hasLauncher()) {
        if (d->m_name.isEmpty()) {
            d->m_name = WindowManager::windowTitle(winIDs().at(0));
        }
        Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::Name});
    }
}

void TaskManagerItem::desktopChanged(const QString &windowId)
{
    if(currentDesktopWinIDs().contains(windowId)) {
        if(!WindowManager::isOnAllDesktops(windowId) && !WindowManager::isOnCurrentDesktop(windowId)) {
            d->m_winIDsOnCurrentDesktop.removeAll(windowId);
            Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::CurrentDesktopWinIdList, UkuiTaskManager::CurrentWinIdList});
        }
    } else if (d->m_winIDs.contains(windowId)){
        if(WindowManager::isOnAllDesktops(windowId) || WindowManager::isOnCurrentDesktop(windowId)) {
            d->m_winIDsOnCurrentDesktop.append(windowId);
            Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::CurrentDesktopWinIdList, UkuiTaskManager::CurrentWinIdList});
        }
    }
}

void TaskManagerItem::demandsAttentionChanged(const QString &windowId)
{
    if(d->m_winIDs.contains(windowId)) {
        if(WindowManager::isDemandsAttention(windowId)) {
            if(!d->m_demandsAttentionWinIDs.contains(windowId)) {
                d->m_demandsAttentionWinIDs.append(windowId);
                Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::DemandsAttentionWinIdList});
            }
        } else {
            if(d->m_demandsAttentionWinIDs.contains(windowId)) {
                d->m_demandsAttentionWinIDs.removeAll(windowId);
                Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::DemandsAttentionWinIdList});
            }
        }
    }
}

void TaskManagerItem::geometryChanged(const QString &windowId)
{
    if(!d->m_winIDs.contains(windowId)) {
        return;
    }
    const QScreen *oldScreen = d->m_widToScreen.value(windowId);
    if(oldScreen) {
        if(oldScreen->geometry().contains(WindowManager::geometry(windowId).center())) {
            return;
        }
    }
    for(QScreen *screen : QGuiApplication::screens()) {
        if(screen->geometry().contains(WindowManager::geometry(windowId).center())) {
            d->m_widToScreen.insert(windowId, screen);
            break;
        }
    }
    Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::WinIdsOnScreens, UkuiTaskManager::CurrentWinIdList});
}

void TaskManagerItem::refreshWinIdsOnCurrentDesktop()
{
    d->m_winIDsOnCurrentDesktop.clear();
    for(const QString &wid : d->m_winIDs) {
        if(WindowManager::isOnCurrentDesktop(wid) || WindowManager::isOnAllDesktops(wid)) {
            d->m_winIDsOnCurrentDesktop.append(wid);
        }
    }
    Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::CurrentDesktopWinIdList, UkuiTaskManager::CurrentWinIdList});
}

void TaskManagerItem::refreshWinIdsOnScreens()
{
    d->m_widToScreen.clear();
    auto winIds = d->m_winIDs;
    for (QScreen *screen : QGuiApplication::screens()) {
        for(const QString &wid : winIds) {
            if(screen->geometry().contains(WindowManager::geometry(wid).center())) {
                d->m_widToScreen.insert(wid, screen);
                winIds.removeAll(wid);
                break;
            }
        }
    }
    Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::WinIdsOnScreens, UkuiTaskManager::CurrentWinIdList});
}

const QStringList &TaskManagerItem::currentDesktopWinIDs()
{
    return d->m_winIDsOnCurrentDesktop;
}

void TaskManagerItem::updateUnreadMessagesNum(const QString &desktopFile, uint num)
{
    if(desktopFile == d->m_ID) {
        qDebug() << "Update unread messagesNum" << desktopFile << num;
        d->m_unreadMessagesNum = num;
        Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::UnreadMessagesNum});
    }
}

uint TaskManagerItem::unReadMessagesNum()
{
    return d->m_unreadMessagesNum;
}

void TaskManagerItem::newInstanceActionActive()
{
    d->m_xdf.startDetached();
}

void TaskManagerItem::desktopActionActive(const QString &name)
{
    d->m_xdf.actionActivate(name, {});
}

void TaskManagerItem::removeQuickLauncherActionActive()
{
    UkuiTaskManager::self().AddQuickLauncher(d->m_ID, -1);
}

void TaskManagerItem::addQuickLauncherActionActive(int index)
{
    UkuiTaskManager::self().AddQuickLauncher(d->m_ID, index);
}

void TaskManagerItem::exitActionActive()
{
    for(const QString &wid : d->m_winIDsOnCurrentDesktop) {
        WindowManager::closeWindow(wid);
    }
}

const QMap<QString, QScreen *> &TaskManagerItem::winIdOnScreens() const
{
    return d->m_widToScreen;
}




