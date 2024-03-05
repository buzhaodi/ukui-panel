//
// Created by zpf on 2023/10/25.
//

#include "task-manager-filter-model.h"
#include <QDebug>
#include "ukui-task-manager.h"
#include "window-manager.h"
namespace TaskManager {
TaskManagerFilterModel::TaskManagerFilterModel(QObject *parent) : QSortFilterProxyModel(parent)
{
    setFilterRole(UkuiTaskManager::CurrentWinIdList);
}

void TaskManagerFilterModel::setSourceModel(QAbstractItemModel *sourceModel)
{
    m_sourceModel = qobject_cast<TaskManagerModel*>(sourceModel);
    QSortFilterProxyModel::setSourceModel(sourceModel);
    connect(sourceModel, &QAbstractItemModel::dataChanged, this, &TaskManagerFilterModel::onDataChanged);
    m_sourceModel->sort(0, Qt::AscendingOrder);
}

QVariant TaskManagerFilterModel::data(const QModelIndex &index, int role) const
{
    if(role == UkuiTaskManager::CurrentWinIdList && m_screen) {
        return currentWinIdList(index);
    } else if(role == UkuiTaskManager::HasActiveWindow) {
        if(m_screen && mapToSource(index).data(role).toBool()) {
            return currentWinIdList(index).contains(WindowManager::currentActiveWindow());
        }
        return false;
    } else if (role == UkuiTaskManager::Actions) {
        Actions actions = mapToSource(index).data(role).value<Actions>();
        for(auto action : actions) {
            if(action->type() == Action::Type::Exit) {
                QStringList wids = currentWinIdList(index);
                action->setEnabled(!wids.isEmpty());
                action->setParam(wids);
                break;
            }
        }
        return QVariant::fromValue(actions);
    }

    return sourceModel()->data(mapToSource(index), role);
}

void TaskManagerFilterModel::setOrder(const QModelIndex &index, int order)
{
    if(order >= rowCount()) {
        order = rowCount() - 1;
    }
    if(order < 0) {
        order = 0;
    }
    m_sourceModel->setOrder(mapToSource(index), mapToSource(this->index(order, 0)));
}

void TaskManagerFilterModel::addQuickLauncher(const QString &desktopFile, int order)
{
    if(order < 0) {
        m_sourceModel->removeQuickLauncher(desktopFile);
    } else {
        m_sourceModel->addQuickLauncher(desktopFile, mapToSource(index(order, 0)));
    }
}

QScreen *TaskManagerFilterModel::screen() const
{
    return m_screen;;
}

void TaskManagerFilterModel::setScreen(QScreen *screen)
{
    m_screen = screen;
    invalidateFilter();
}

bool TaskManagerFilterModel::filterAcceptsRow(int source_row, const QModelIndex &source_parent) const
{
    QModelIndex sourceIndex = sourceModel()->index(source_row, 0, source_parent);
    if (sourceIndex.data(UkuiTaskManager::QuickLauncherIndex).toInt() < 0) {
        QMap<QString, QScreen *> widToScreen = sourceIndex.data(
                UkuiTaskManager::WinIdsOnScreens).value<QMap<QString, QScreen *>>();
        if (widToScreen.isEmpty()) {
            return false;
        }
        for (const QString &wid: sourceIndex.data(UkuiTaskManager::CurrentDesktopWinIdList).toStringList()) {
            if (widToScreen.value(wid) == m_screen) {
                return true;
            }
        }
        return false;
    } else {
        return true;
    }
}

void TaskManagerFilterModel::openMenu(const Actions &modelActions, const QModelIndex &index)
{
    if (m_contextMenu) {
        m_contextMenu->close();
    }

    auto *menu = new QMenu;
    menu->setAttribute(Qt::WA_DeleteOnClose);

    for(const TaskManager::Action* action : modelActions) {
        if(action->enabled()) {
            menu->addAction(action->internalAction());
        }
    }

    if (menu->actions().isEmpty()) {
        delete menu;
        return;
    }
    m_contextMenu = menu;
    menu->popup(QCursor::pos());
}

QStringList TaskManagerFilterModel::currentWinIdList(const QModelIndex &index) const
{
    QStringList wins;
    auto winIdOnScreen = mapToSource(index).data(UkuiTaskManager::WinIdsOnScreens).value<QMap<QString, QScreen *>>();
    for(const QString &wid : mapToSource(index).data(UkuiTaskManager::CurrentDesktopWinIdList).toStringList()) {
        if(m_screen == winIdOnScreen.value(wid)) {
            wins.append(wid);
        }
    }
    return wins;
}

void TaskManagerFilterModel::onDataChanged(const QModelIndex &topLeft, const QModelIndex &bottomRight,
                                           const QVector<int> &roles)
{
    Q_EMIT dataChanged(mapFromSource(topLeft), mapFromSource(bottomRight), roles);
    if(roles.contains(UkuiTaskManager::CurrentDesktopWinIdList) || roles.contains(UkuiTaskManager::WinIdsOnScreens)) {
        Q_EMIT dataChanged(mapFromSource(topLeft), mapFromSource(bottomRight), {UkuiTaskManager::HasActiveWindow});
    }
}

void TaskManagerFilterModel::launch(const QModelIndex &index)
{
    m_sourceModel->launch(mapToSource(index));
}
}