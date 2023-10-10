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

#include "task-manager-model.h"
#include <QAbstractItemModel>
#include <QDebug>
#include <QMenu>
#include "ukui-task-manager.h"

namespace TaskManager {
TaskManagerModel::TaskManagerModel(QObject *parent) : QSortFilterProxyModel(parent)
{
}

void TaskManagerModel::setSourceModel(QAbstractItemModel *sourceModel)
{
    QSortFilterProxyModel::setSourceModel(sourceModel);
    connect(sourceModel, &QAbstractItemModel::rowsInserted, this, &TaskManagerModel::onRowInsert);
    connect(sourceModel, &QAbstractItemModel::rowsAboutToBeRemoved, this, &TaskManagerModel::onRowRemoved);
    connect(sourceModel, &QAbstractItemModel::rowsRemoved, this, &TaskManagerModel::invalidate);
    initOrderData();
    m_sourceModel = qobject_cast<UkuiTaskManager*>(sourceModel);
}

QModelIndex TaskManagerModel::index(int row, int column, const QModelIndex &parent) const
{
    if (row < 0 || column != 0) {
        return {};
    }
    return createIndex(row, column);
}

bool TaskManagerModel::lessThan(const QModelIndex &source_left, const QModelIndex &source_right) const
{
    return m_order.value(mapToSource(source_left)) < m_order.value(mapToSource(source_right));
}

void TaskManagerModel::initOrderData()
{
    QAbstractItemModel *source = sourceModel();
    beginResetModel();
    for(int i = 0; i < sourceModel()->rowCount(); ++i) {
        QModelIndex sourceIndex = source->index(i, 0);
        int quickLaunchIndex  = source->data(sourceIndex, UkuiTaskManager::QuickLauncherIndex).toInt();
        if(quickLaunchIndex >= 0) {
            m_order.insert(sourceIndex, quickLaunchIndex);
        } else {
            m_order.insert(sourceIndex, m_order.size());
        }
    }
    endResetModel();
    invalidate();
}

QVariant TaskManagerModel::data(const QModelIndex &index, int role) const
{
    return sourceModel()->data(mapToSource(index), role);
}

void TaskManagerModel::onRowRemoved(const QModelIndex &parent, int first, int last)
{
    for(int sourceIndex = first; sourceIndex <= last; ++sourceIndex) {
        QModelIndex removeIndex = sourceModel()->index(sourceIndex, 0);
        int order = m_order.value(removeIndex);
        beginRemoveRows(QModelIndex(), order, order);
        m_order.remove(removeIndex);
        QHashIterator<QPersistentModelIndex, int> iter(m_order);
        while(iter.hasNext()) {
            iter.next();
            if(iter.value() > order) {
                m_order.insert(iter.key(), iter.value() - 1);
            }
        }
        endRemoveRows();
    }
}

void TaskManagerModel::onRowInsert(const QModelIndex &parent, int first, int last)
{
    beginResetModel();
    for(int sourceIndex = first; sourceIndex <= last; ++sourceIndex) {
        QModelIndex insertIndex = sourceModel()->index(sourceIndex, 0);
        int quickLauncherIndex = sourceModel()->data(insertIndex, UkuiTaskManager::QuickLauncherIndex).toInt();
        if(quickLauncherIndex < 0) {
            m_order.insert(insertIndex, m_order.size());
        } else {
            QString desktopFile = sourceModel()->data(insertIndex, UkuiTaskManager::Id).toString();
            if(m_quickLauncherCache.contains(desktopFile)) {
                m_order.insert(insertIndex, m_quickLauncherCache.take(desktopFile));
            } else {
                m_order.insert(insertIndex, m_order.size());
            }
        }
    }
    endResetModel();
    invalidate();
}

void TaskManagerModel::setOrder(const QModelIndex &index, int order)
{
    QModelIndex sourceIndex = mapToSource(index);
    int oldOrder = m_order.value(sourceIndex);
    if(oldOrder == order) {
        return;
    }
    int oldQuickLauncher = sourceModel()->data(sourceIndex, UkuiTaskManager::QuickLauncherIndex).toInt();
    QHashIterator<QPersistentModelIndex, int> iter(m_order);
    if(oldOrder < order) {
        int launcherCount = 0;
        iter.toFront();
        beginResetModel();
        m_order.insert(sourceIndex, order);
        while(iter.hasNext()) {
            iter.next();
            if(iter.value() > oldOrder && iter.value() <= order && iter.key() != sourceIndex) {
                m_order.insert(iter.key(), iter.value() - 1);
                if(sourceModel()->data(iter.key(), UkuiTaskManager::QuickLauncherIndex).toInt() >= 0) {
                    launcherCount++;
                }
            }
        }
        endResetModel();
        if(oldQuickLauncher >= 0 && launcherCount > 0) {
            m_sourceModel->AddQuickLauncher(sourceModel()->data(sourceIndex, UkuiTaskManager::Id).toString(),
                                            oldQuickLauncher + launcherCount);
        }
    } else {
        int launcherCount = 0;
        iter.toFront();
        beginResetModel();
        m_order.insert(sourceIndex, order);
        while(iter.hasNext()) {
            iter.next();
            if(iter.value() >= order && iter.value() < oldOrder && iter.key() != sourceIndex) {
                m_order.insert(iter.key(), iter.value() + 1);
                if(sourceModel()->data(iter.key(), UkuiTaskManager::QuickLauncherIndex).toInt() >= 0) {
                    launcherCount++;
                }
            }
        }
        endResetModel();
        if(oldQuickLauncher >= 0 && launcherCount > 0) {
            m_sourceModel->AddQuickLauncher(sourceModel()->data(sourceIndex, UkuiTaskManager::Id).toString(),
                                            oldQuickLauncher - launcherCount);
        }
    }
    invalidate();
}

void TaskManagerModel::addQuickLauncher(const QString &desktopFile, int order)
{
    m_quickLauncherCache.insert(desktopFile, order);

    m_sourceModel->AddQuickLauncher(desktopFile, quickLauncherCountBeforeIndex(order));
}

void TaskManagerModel::actionActivate(const QModelIndex &index, Action::Type type, QVariant param)
{
    if(type == Action::Type::AddQuickLauncher) {
        param = QVariant::fromValue(quickLauncherCountBeforeIndex(index.row()));
    }
    m_sourceModel->actionActivate(mapToSource(index), type, param);
}

QModelIndex TaskManagerModel::mapToSource(const QModelIndex &proxyIndex) const
{
    return m_order.key(proxyIndex.row());
}

QModelIndex TaskManagerModel::mapFromSource(const QModelIndex &sourceIndex) const
{
    return index(m_order.value(sourceIndex), 0, {});
}

int TaskManagerModel::quickLauncherCountBeforeIndex(int index)
{
    int launcherCount = 0;
    QHashIterator<QPersistentModelIndex, int> iter(m_order);
    while(iter.hasNext()) {
        iter.next();
        if(iter.value() < index) {
            if(sourceModel()->data(iter.key(), UkuiTaskManager::QuickLauncherIndex).toInt() >= 0) {
                launcherCount++;
            }
        }
    }
    return launcherCount;
}

int TaskManagerModel::rowCount(const QModelIndex &parent) const
{
    return sourceModel()->rowCount();
}

void TaskManagerModel::openMenu(const QVariant &modelActions, const QModelIndex &index)
{
    TaskManager::Actions actions;
    if (modelActions.canConvert<TaskManager::Actions>()) {
        actions = modelActions.value<TaskManager::Actions>();
    } else {
        qWarning() << "actions is not available!";
        return;
    }

    if (m_contextMenu) {
        m_contextMenu->close();
    }

    QMenu *menu = new QMenu;
    menu->setAttribute(Qt::WA_DeleteOnClose);

    for(auto action : actions) {
        QAction *myActions = new QAction(action.icon(), action.displayName(), menu);
        connect(myActions, &QAction::triggered, this, [index, action, this] {
            actionActivate(index, action.type());
        });
        menu->addAction(myActions);
    }

    if (menu->actions().isEmpty()) {
        delete menu;
        return;
    }
    m_contextMenu = menu;
    menu->popup(QCursor::pos());
}
} // UkuiTaskManager