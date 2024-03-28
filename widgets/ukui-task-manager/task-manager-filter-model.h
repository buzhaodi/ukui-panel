//
// Created by zpf on 2023/10/25.
//

#ifndef UKUI_PANEL_TASK_MANAGER_FILTER_MODEL_H
#define UKUI_PANEL_TASK_MANAGER_FILTER_MODEL_H

#include <QSortFilterProxyModel>
#include <QScreen>
#include <QMenu>
#include <QPointer>
#include <QQuickItem>
#include "actions.h"
#include "ukui-task-manager.h"

namespace TaskManager {
class TaskManagerFilterModel : public QSortFilterProxyModel
{
Q_OBJECT
    Q_PROPERTY(QScreen *screen READ screen WRITE setScreen)
public:
    explicit TaskManagerFilterModel(QObject *parent = nullptr);

    Q_INVOKABLE void setSourceModel(QAbstractItemModel *sourceModel) override;
    QVariant data(const QModelIndex &index, int role) const override;

    Q_INVOKABLE void setOrder(const QModelIndex &index, int order);
    /**
     * 右键菜单
     * @param showDisabledActions
     * @param actions
     */
    Q_INVOKABLE bool openMenu(const bool &showDisabledActions, const TaskManager::Actions &actions, QQuickItem *item);
    Q_INVOKABLE void addQuickLauncher(const QString &desktopFile, int order);
    Q_INVOKABLE void launch(const QModelIndex &index);

    QScreen *screen() const;
    void setScreen(QScreen *screen);

protected:
    bool filterAcceptsRow(int source_row, const QModelIndex &source_parent) const override;

private:
    QStringList currentWinIdList(const QModelIndex &index) const;
    void onDataChanged(const QModelIndex &topLeft, const QModelIndex &bottomRight, const QVector<int> &roles = QVector<int>());
    UkuiTaskManager *m_sourceModel = nullptr;
    QScreen *m_screen = nullptr;
    QPointer<QMenu> m_contextMenu;

Q_SIGNALS:
    void menuAboutToHide();
};
}

#endif //UKUI_PANEL_TASK_MANAGER_FILTER_MODEL_H
