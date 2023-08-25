#ifndef TASKMANAGERVIEW_H
#define TASKMANAGERVIEW_H

#include <QQuickView>
#include <QMainWindow>
#include <QPointer>

#include "window-thumbnail-view.h"
#include "task-manager-model.h"

class TaskManagerView : public QQuickView
{
    Q_OBJECT
public:
    TaskManagerView(QWindow *parent = nullptr);
    ~TaskManagerView() = default;

    Q_INVOKABLE void openMenu(const QVariant &modelActions, const int &index);
private:
    void initWindow();

private:
    WindowThumbnailView *m_windowThumbnailView = nullptr;
    TaskManager::TaskManagerModel *m_model = nullptr;
    QPointer<QMenu> m_contextMenu;
};

#endif // TASKMANAGERVIEW_H
