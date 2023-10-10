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

class TaskManagerModel : public QSortFilterProxyModel
{
    Q_OBJECT
public:
    explicit TaskManagerModel(QObject *parent = nullptr);
    Q_INVOKABLE void setSourceModel(QAbstractItemModel *sourceModel) override;
    QModelIndex index(int row, int column, const QModelIndex &parent) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QModelIndex mapToSource(const QModelIndex &proxyIndex) const override;
    QModelIndex mapFromSource(const QModelIndex &sourceIndex) const override;
    int rowCount(const QModelIndex &parent) const override;
    /**
     * 交换位置
     * @param index
     * @param order
     */
    Q_INVOKABLE void setOrder(const QModelIndex &index, int order);
    /**
     * 增加新的快速启动按钮(拖入)
     * @param desktopFile
     * @param order
     */
    Q_INVOKABLE void addQuickLauncher(const QString &desktopFile, int order);
    /**
     * 执行action
     * @param index
     * @param int
     */
    Q_INVOKABLE void actionActivate(const QModelIndex &index, Action::Type type, QVariant param = QVariant());
    /**
     * 图标右键菜单
     * @param modelActions
     * @param index
     */
    Q_INVOKABLE void openMenu(const QVariant &modelActions, const QModelIndex &index);

protected:
    bool lessThan(const QModelIndex &source_left, const QModelIndex &source_right) const override;

private Q_SLOTS:
    void onRowRemoved(const QModelIndex &parent, int first, int last);
    void onRowInsert(const QModelIndex &parent, int first, int last);

private:
    void initOrderData();
    int quickLauncherCountBeforeIndex(int index);

private:
    QHash<QPersistentModelIndex, int> m_order;
    UkuiTaskManager *m_sourceModel = nullptr;
    QMap<QString, int> m_quickLauncherCache;
    QPointer<QMenu> m_contextMenu;
};

} // UkuiTaskManager

#endif //UKUI_TASK_MANAGER_TASK_MANAGER_MODEL_H
