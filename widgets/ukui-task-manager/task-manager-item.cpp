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
#include <windowmanager/windowmanager.h>
#include <KWindowSystem>
#include <XdgDesktopFile>
#include <QDebug>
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
        for(Action &action : d->m_actions) {
            if(action.type() == Action::Type::RemoveQuickLauncher) {
                action.setType(Action::Type::AddQuickLauncher);
                action.setDisplayName(tr("Add launcher to panel"));
                action.setIcon(QIcon::fromTheme("ukui-fixed-symbolic"));
                action.setName("Add launcher");
                Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::Actions});
            }
        }
    } else if(index >= 0 && d->m_quickLauncherIndex < 0) {
        for(Action &action : d->m_actions) {
            if(action.type() == Action::Type::AddQuickLauncher) {
                action.setType(Action::Type::RemoveQuickLauncher);
                action.setDisplayName(tr("Remove launcher from panel"));
                action.setIcon(QIcon::fromTheme("ukui-unfixed-symbolic"));
                action.setName("Remove launcher");
                Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::Actions});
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

void TaskManagerItem::addWinID(const QString &winID)
{
    if(d->m_winIDs.contains(winID)) {
        return;
    }
    d->m_winIDs.append(winID);
    Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::WinIDList});
    if(kdk::WindowManager::isOnCurrentDesktop(winID) || kdk::WindowManager::isOnAllDesktops(winID)) {
        if(d->m_winIDsOnCurrentDesktop.isEmpty()) {
            d->m_actions.append(Action("Exit", tr("Exit"), QIcon::fromTheme("application-exit-symbolic"), Action::Type::Exit));
            Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::Actions});
        }
        d->m_winIDsOnCurrentDesktop.append(winID);
        Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::CurrentDesktopWinIDList});
    }
}

void TaskManagerItem::removeWinID(const QString &winID)
{
    if(d->m_winIDs.removeAll(winID)) {
        Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::WinIDList});
    }
    if(d->m_winIDsOnCurrentDesktop.removeAll(winID)) {
        Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::CurrentDesktopWinIDList});
        if(d->m_winIDsOnCurrentDesktop.isEmpty()) {
            d->m_actions.removeAll(Action("Exit", {}, {}, Action::Type::Exit));
            Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::Actions});
        }
    }

    if(winID == d->m_groupLeader) {
        //TODO:如果删除的是leader，重新获取icon,name,group
    }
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
    connect(kdk::WindowManager::self(), &kdk::WindowManager::currentDesktopChanged, this,
            &TaskManagerItem::refreshWinIdsOnCurrentDesktop);
    d->m_name = d->m_xdf.localizedValue("Name").toString();
    d->m_icon = d->m_xdf.icon();
    if(!winIDs().isEmpty()) {
        d->m_winIDsOnCurrentDesktop.clear();
        for(const QString &wid : d->m_winIDs) {
            if(kdk::WindowManager::isOnCurrentDesktop(wid) || kdk::WindowManager::isOnAllDesktops(wid)) {
                d->m_winIDsOnCurrentDesktop.append(wid);
            }
        }
        //TODO： 获取groupLeader窗口的图标？
        if(d->m_icon.isNull()) {
            d->m_icon = kdk::WindowManager::getWindowIcon(winIDs().at(0));
        }
        if(d->m_name.isEmpty()) {
            d->m_name = kdk::WindowManager::getWindowTitle(winIDs().at(0));
        }
    }

    if(!winIDs().isEmpty()) {
        d->m_group =  kdk::WindowManager::getWindowGroup(winIDs().at(0));
    }

    //添加Action
    if(d->m_xdf.isValid()) {
        d->m_actions.append(Action(d->m_xdf.name(), d->m_xdf.name(), d->m_xdf.icon(), Action::Type::NewInstance));
    }
    for(const QString &action : d->m_xdf.actions()) {
        d->m_actions.append(Action(action, d->m_xdf.actionName(action), d->m_xdf.actionIcon(action), Action::Type::DesktopAction));
    }
    if(hasLauncher()) {
        d->m_actions.append(Action("Remove launcher", tr("Remove launcher from panel"), QIcon::fromTheme("ukui-unfixed-symbolic"), Action::Type::RemoveQuickLauncher));
    } else {
        d->m_actions.append(Action("Add launcher", tr("Add launcher to panel"), QIcon::fromTheme("ukui-fixed-symbolic"), Action::Type::AddQuickLauncher));
    }
    if(!currentDesktopWinIDs().isEmpty()) {
        d->m_actions.append(Action("Exit", tr("Exit"), QIcon::fromTheme("application-exit-symbolic"), Action::Type::Exit));
    }
    Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::Actions,
                                    UkuiTaskManager::Id,
                                    UkuiTaskManager::Icon,
                                    UkuiTaskManager::Name});
}

void TaskManagerItem::actionActivate(Action::Type type, const QVariant &param)
{
    int i = 0;
    for(; i < d->m_actions.size(); ++i) {
        if(d->m_actions.at(i).type() == type) {
            break;
        }
    }
    if(i == d->m_actions.size()) {
        return;
    }
    Action action = d->m_actions.at(i);
    qDebug() << "TaskManagerItem" << action.type() << param;
    switch (type) {
        case Action::Invalid:
            break;
        case Action::NewInstance:
            //TODO 使用kylin-app-manager
            d->m_xdf.startDetached();
            break;
        case Action::DesktopAction:
            d->m_xdf.actionActivate(action.name(), {});
            break;
        case Action::RemoveQuickLauncher:
            UkuiTaskManager::self().AddQuickLauncher(d->m_ID, -1);
            break;
        case Action::AddQuickLauncher:
            UkuiTaskManager::self().AddQuickLauncher(d->m_ID, param.toInt());
            break;
        case Action::Exit:
            for(const QString &wid : d->m_winIDsOnCurrentDesktop) {
                kdk::WindowManager::closeWindow(wid);
            }
            break;
        default:
            break;
    }
}

Actions TaskManagerItem::actions() const
{
    return d->m_actions;
}

QStringList TaskManagerItem::demandsAttentionWinIDs() const
{
    return d->m_demandsAttentionWinIDs;
}

void TaskManagerItem::windowChanged(const QString &winID)
{
    if(!hasLauncher()) {
        //TODO： 获取groupLeader窗口的图标，获取不到的话试图获取其对应的desktop文件的图标，再获取不到的话显示默认图标
        d->m_icon = kdk::WindowManager::getWindowIcon(winIDs().at(0));
        if(d->m_icon.isNull()) {
            d->m_icon = d->m_xdf.icon();
        }
        if(d->m_name.isEmpty()) {
            d->m_name = kdk::WindowManager::getWindowTitle(winIDs().at(0));
        }
        Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::Icon, UkuiTaskManager::Name});
    }
//    qDebug() << "windowChanged" << winID << kdk::WindowManager::isOnCurrentDesktop(winID)
//             << kdk::WindowManager::getWindowTitle(winID)
//             << kdk::WindowManager::skipTaskBar(winID);
    if(currentDesktopWinIDs().contains(winID)) {
        if(!kdk::WindowManager::isOnAllDesktops(winID) && !kdk::WindowManager::isOnCurrentDesktop(winID)) {
            d->m_winIDsOnCurrentDesktop.removeAll(winID);
            Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::CurrentDesktopWinIDList});
        }
    } else {
        if(kdk::WindowManager::isOnAllDesktops(winID) || kdk::WindowManager::isOnCurrentDesktop(winID)) {
            d->m_winIDsOnCurrentDesktop.append(winID);
            Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::CurrentDesktopWinIDList});
        }
    }
    bool demandsAttention = KWindowInfo(winID.toUInt(), NET::WMState).hasState(NET::DemandsAttention);
    if(demandsAttention) {
        if(!d->m_demandsAttentionWinIDs.contains(winID)) {
            Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::DemandsAttentionWinIDList});
            d->m_demandsAttentionWinIDs.append(winID);
        }
    } else {
        if(d->m_demandsAttentionWinIDs.contains(winID)) {
            d->m_demandsAttentionWinIDs.removeAll(winID);
            Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::DemandsAttentionWinIDList});
        }
    }
}

void TaskManagerItem::refreshWinIdsOnCurrentDesktop()
{
    d->m_winIDsOnCurrentDesktop.clear();
    for(const QString &wid : d->m_winIDs) {
        if(kdk::WindowManager::isOnCurrentDesktop(wid) || kdk::WindowManager::isOnAllDesktops(wid)) {
            d->m_winIDsOnCurrentDesktop.append(wid);
        }
    }
    Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::CurrentDesktopWinIDList});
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





