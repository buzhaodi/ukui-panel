//
// Created by qiqi on 23-7-19.
//

#ifndef UKUI_TASK_MANAGER_TASKVIEW_H
#define UKUI_TASK_MANAGER_TASKVIEW_H

#include <QQuickView>
#include <QPointer>
#include <QMenu>

class WindowThumbnailView : public QQuickView
{
    Q_OBJECT
    Q_PROPERTY(bool viewShow READ viewShow WRITE setViewShow NOTIFY viewShowChanged)
    Q_PROPERTY(bool menuShow READ menuShow WRITE setMenuShow NOTIFY menuShowChanged)
    Q_PROPERTY(QPoint viewPoint READ viewPoint WRITE setViewPoint NOTIFY viewPointChanged)
    Q_PROPERTY(QStringList viewModel READ viewModel WRITE setViewModel NOTIFY viewModelChanged)
public:
    explicit WindowThumbnailView(QWindow *parent = nullptr);
    ~WindowThumbnailView() = default;

    bool viewShow() const;
    void setViewShow(const bool &viewShow);

    bool menuShow() const;
    void setMenuShow(const bool &menuShow);

    QStringList viewModel() const;
    void setViewModel(const QStringList &model);

    QPoint viewPoint() const;
    void setViewPoint(const QPoint &point);

    Q_INVOKABLE void openMenu(const QString &winId);

protected:
    bool event(QEvent *event);

private:
    QStringList m_viewModel;
    QPoint m_viewPoint;
    QPointer<QMenu> m_contextMenu;
    bool m_viewShow = false;
    bool m_menuShow = false;

Q_SIGNALS:
    void viewModelChanged(QStringList m_viewModel);
    void viewPointChanged(QPoint m_viewPoint);
    void viewShowChanged(bool m_viewShow);
    void menuShowChanged(bool m_menuShow);
};


#endif //UKUI_TASK_MANAGER_TASKVIEW_H
