#include <QQmlEngine>
#include <QQmlContext>
#include <QDebug>
#include <QMenu>
#include <QQuickView>
#include <windowmanager/windowmanager.h>
#include <KWindowSystem>

#include "actions.h"
#include "theme-icon.h"
#include "task-manager-view.h"
#include "ukui-task-manager.h"
#include "window-thumbnail/x-window-thumbnail.h"

TaskManagerView::TaskManagerView(QWindow *parent)
{
    initWindow();
}

void TaskManagerView::openMenu(const QVariant &modelActions, const int &index)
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
            QModelIndex modelIndex = m_model->index(index, 0, QModelIndex());
            m_model->actionActivate(modelIndex, action.type());
            qDebug() << "action---TaskManagerView" << action.type();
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

void TaskManagerView::initWindow()
{
    setResizeMode(QQuickView::SizeViewToRootObject);
    m_windowThumbnailView = new WindowThumbnailView();

    m_model = new TaskManager::TaskManagerModel();
    m_model->setSourceModel(&TaskManager::UkuiTaskManager::self());

    engine()->rootContext()->setContextProperty("taskView", this);
    engine()->rootContext()->setContextProperty("taskModel", &TaskManager::UkuiTaskManager::self());
    engine()->rootContext()->setContextProperty("proxyModel", m_model);
    engine()->rootContext()->setContextProperty("thumbnailView", m_windowThumbnailView);

    qmlRegisterType<TaskManager::ThemeIcon>("org.ukui.taskManager.core", 1, 0, "ThemeIcon");

    setSource(QUrl("qrc:/main.qml"));

    kdk::WindowManager::setSkipTaskBar(this, true);
//    kdk::WindowManager::setSkipSwitcher(this, true);
//垃圾，不好使
//    kdk::WindowManager::setOnAllDesktops(winId());
//    KWindowSystem::setType(winId(), NET::Dock);
    KWindowSystem::setOnAllDesktops(winId(), true);
}
