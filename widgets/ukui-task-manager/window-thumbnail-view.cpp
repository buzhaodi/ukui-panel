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
 *  * Authors: qiqi49 <qiqi@kylinos.cn>
 *
 */

#include <QQmlEngine>
#include <QQmlContext>

#include "window-thumbnail-view.h"
#include "ukui-task-manager.h"
#include "window-thumbnail/x-window-thumbnail.h"
#include "actions.h"

#include <windowmanager/windowmanager.h>

ThumbnailView &ThumbnailView::self()
{
    static ThumbnailView s_self;
    return s_self;
}

QStringList ThumbnailView::viewModel() const
{
    return m_viewModel;
}

void ThumbnailView::setViewModel(const QStringList &model)
{
    m_viewModel.clear();

    if (model.isEmpty()) {
        return;
    }
    m_viewModel = model;

    Q_EMIT viewModelChanged(m_viewModel);
}

QPoint ThumbnailView::viewPoint() const
{
    return m_viewPoint;
}

void ThumbnailView::setViewPoint(const QPoint &point)
{
    m_viewPoint = QPoint(point.x(), point.y() - height());
}

bool ThumbnailView::event(QEvent *event)
{
    switch (event->type()) {
    case QEvent::Expose: {
        if (isExposed()) {
            kdk::WindowManager::setSkipTaskBar(this, true);
            kdk::WindowManager::setSkipSwitcher(this, true);
            kdk::WindowManager::setGeometry(this, QRect(m_viewPoint, QSize(width(), height())));
        }
        break;
    }
    default:
        break;
    }
    return QQuickWindow::event(event);
}

ThumbnailView::ThumbnailView(QWindow *parent)
{
    setResizeMode(QQuickView::SizeViewToRootObject);
    setFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::WindowDoesNotAcceptFocus);
    setColor("transparent");

    engine()->rootContext()->setContextProperty("thumbnailView", this);
    engine()->rootContext()->setContextProperty("taskModel", &TaskManager::UkuiTaskManager::self());
    setSource(QUrl("qrc:/org.ukui.panel.taskManager/qml/ThumbnailView.qml"));
}

void ThumbnailView::setViewShow(const bool &viewShow)
{
    m_viewShow = viewShow;
    if (!m_viewShow) {
        hide();
    }
}

bool ThumbnailView::viewShow() const
{
    return m_viewShow;
}

QString ThumbnailView::getWinId() const
{
    return QString::number(QWindow::winId());
}
