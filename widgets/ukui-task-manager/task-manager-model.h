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

#ifndef UKUI_TASK_MANAGER_TASK_MANAGER_MODEL_H
#define UKUI_TASK_MANAGER_TASK_MANAGER_MODEL_H
#include <QSortFilterProxyModel>
#include <QPersistentModelIndex>
#include <QHash>
#include <QObject>
#include <QMenu>
#include <QPointer>
#include "ukui-task-manager.h"

namespace TaskManager {

class TaskManagerModel : public QAbstractListModel
{
    Q_OBJECT

public:
    explicit TaskManagerModel(UkuiTaskManager *parent = nullptr);
    QHash<int, QByteArray> roleNames() const override;
    QModelIndex index(int row, int column, const QModelIndex &parent) const override;
    int rowCount(const QModelIndex &parent) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    /**
     * 交换位置
     * @param index
     * @param order
     */
    void setOrder(const QModelIndex &oldIndex, const QModelIndex &newIndex);
    /**
     * 增加新的快速启动按钮(拖入)
     * @param desktopFile
     * @param order
     */
    void addQuickLauncher(const QString &desktopFile, const QModelIndex &newIndex);
    void  removeQuickLauncher(const QString &desktopFile);
    void launch(const QModelIndex &index);

private Q_SLOTS:
    void onRowInserted(const QModelIndex &parent, int first, int last);
    void onRowRemoved(const QModelIndex &parent, int first, int last);

private:
    int quickLauncherCountBeforeRow(int row) const;

private:
    UkuiTaskManager *m_sourceModel = nullptr;
    QMap<QString, int> m_quickLauncherCache;
    QPointer<QMenu> m_contextMenu;
    QVector<QPersistentModelIndex> m_data;
};

} // UkuiTaskManager

#endif //UKUI_TASK_MANAGER_TASK_MANAGER_MODEL_H
