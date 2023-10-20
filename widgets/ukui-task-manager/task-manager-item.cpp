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
#include "window-manager.h"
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

void TaskManagerItem::addWinID(const QString &winID)
{
    if(d->m_winIDs.contains(winID)) {
        return;
    }
    d->m_winIDs.append(winID);
    Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::WinIDList});
    if(WindowManager::isOnCurrentDesktop(winID) || WindowManager::isOnAllDesktops(winID)) {
        if(d->m_winIDsOnCurrentDesktop.isEmpty()) {
            d->m_actions.append(new Action("Exit", tr("Exit"), QIcon::fromTheme("application-exit-symbolic"), Action::Type::Exit));
            connect(d->m_actions.last(), &Action::actionTriggered, this, &TaskManagerItem::exitActionActive);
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
    connect(WindowManager::self(), &WindowManager::currentDesktopChanged, this,
            &TaskManagerItem::refreshWinIdsOnCurrentDesktop);
    d->m_name = d->m_xdf.localizedValue("Name").toString();
    d->m_icon = d->m_xdf.icon();
    if(!winIDs().isEmpty()) {
        d->m_winIDsOnCurrentDesktop.clear();
        for(const QString &wid : d->m_winIDs) {
            if(WindowManager::isOnCurrentDesktop(wid) || WindowManager::isOnAllDesktops(wid)) {
                d->m_winIDsOnCurrentDesktop.append(wid);
            }
        }
        //TODO： 获取groupLeader窗口的图标？
        if(d->m_icon.isNull()) {
            d->m_icon = WindowManager::windowIcon(winIDs().at(0));
        }
        if(d->m_name.isEmpty()) {
            d->m_name = WindowManager::windowTitle(winIDs().at(0));
        }
    }

    if(!winIDs().isEmpty()) {
        d->m_group =  WindowManager::windowGroup(winIDs().at(0));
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

void TaskManagerItem::windowChanged(const QString &winID)
{
    if(!hasLauncher()) {
        //TODO： 获取groupLeader窗口的图标，获取不到的话试图获取其对应的desktop文件的图标，再获取不到的话显示默认图标
        d->m_icon = WindowManager::windowIcon(winIDs().at(0));
        if(d->m_icon.isNull()) {
            d->m_icon = d->m_xdf.icon();
        }
        if(d->m_name.isEmpty()) {
            d->m_name = WindowManager::windowTitle(winIDs().at(0));
        }
        Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::Icon, UkuiTaskManager::Name});
    }
//    qDebug() << "windowChanged" << winID << WindowManager::isOnCurrentDesktop(winID)
//             << WindowManager::windowTitle(winID)
//             << kWindowManager::skipTaskBar(winID);
    if(currentDesktopWinIDs().contains(winID)) {
        if(!WindowManager::isOnAllDesktops(winID) && !WindowManager::isOnCurrentDesktop(winID)) {
            d->m_winIDsOnCurrentDesktop.removeAll(winID);
            Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::CurrentDesktopWinIDList});
        }
    } else {
        if(WindowManager::isOnAllDesktops(winID) || WindowManager::isOnCurrentDesktop(winID)) {
            d->m_winIDsOnCurrentDesktop.append(winID);
            Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::CurrentDesktopWinIDList});
        }
    }
    if(WindowManager::isDemandsAttention(winID)) {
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

void TaskManagerItem::iconChanged(const QString &windowId)
{
    Q_UNUSED(windowId)
    if(!hasLauncher()) {
        d->m_icon = WindowManager::windowIcon(winIDs().at(0));
        if(d->m_icon.isNull()) {
            d->m_icon = d->m_xdf.icon();
        }
        Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::Icon});
    }
}

void TaskManagerItem::titleChanged(const QString &windowId)
{
    Q_UNUSED(windowId)
    if(!hasLauncher()) {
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
            Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::CurrentDesktopWinIDList});
        }
    } else {
        if(WindowManager::isOnAllDesktops(windowId) || WindowManager::isOnCurrentDesktop(windowId)) {
            d->m_winIDsOnCurrentDesktop.append(windowId);
            Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::CurrentDesktopWinIDList});
        }
    }
}

void TaskManagerItem::demandsAttentionChanged(const QString &windowId)
{
    if(WindowManager::isDemandsAttention(windowId)) {
        if(!d->m_demandsAttentionWinIDs.contains(windowId)) {
            d->m_demandsAttentionWinIDs.append(windowId);
            Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::DemandsAttentionWinIDList});
        }
    } else {
        if(d->m_demandsAttentionWinIDs.contains(windowId)) {
            d->m_demandsAttentionWinIDs.removeAll(windowId);
            Q_EMIT dataUpdated(QVector<int>{UkuiTaskManager::DemandsAttentionWinIDList});
        }
    }
}

void TaskManagerItem::refreshWinIdsOnCurrentDesktop()
{
    d->m_winIDsOnCurrentDesktop.clear();
    for(const QString &wid : d->m_winIDs) {
        if(WindowManager::isOnCurrentDesktop(wid) || WindowManager::isOnAllDesktops(wid)) {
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





