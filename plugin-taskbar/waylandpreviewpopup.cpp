#include "waylandpreviewpopup.h"

#include <QCoreApplication>
#include<QDebug>

WaylandSource::WaylandSource(QObject *parent)
    : QObject{parent}
{
    m_connection = KWayland::Client::ConnectionThread::fromApplication(this);

    if (!m_connection) {
        return;
    }

    m_registry = new KWayland::Client::Registry(this);
    m_registry->create(m_connection);
    QObject::connect(m_registry, &KWayland::Client::Registry::plasmaWindowManagementAnnounced,
                     [this](quint32 name, quint32 version) {
        m_windowManagement = m_registry->createPlasmaWindowManagement(name, version, this);
        connect(m_windowManagement, &KWayland::Client::PlasmaWindowManagement::windowCreated, this, [this](KWayland::Client::PlasmaWindow *w) {
            m_widToUuid.insert(w->internalId(), w->uuid());
            if (w->title() == "ukui-panel wayland preview") {
                m_popupWinId = w->internalId();
            }
            if (w->title().contains("ukui-panel wayland preview")) {
                m_popupWinIdList.append(w->internalId());
            }
        });

    });

    m_registry->setup();
    m_connection->roundtrip();

}

QUuid WaylandSource::getUuidFromWid(qint64 winId)
{
    QUuid uuid = m_widToUuid.value(winId);
    if (uuid != "") {
        qDebug() << __func__ << "Window winId is :" << winId;
        qDebug() << __func__ <<"Window uuid is :" << uuid;
        return uuid;
    } else {
        qDebug() << "Can't get window uuid from winId" << winId;
        return "";
    }
}

qint64 WaylandSource::getWinIdFromUuid(QUuid uuid)
{
    qint64 winId = m_widToUuid.key(uuid);
    if (winId != 0) {
        qDebug() << __func__ << "Window winId is :" << winId;
        return winId;
    } else {
        qDebug() << "Can't get window winId from uuid" << winId;
        return 0;
    }

}

WaylandPreviewPopup::WaylandPreviewPopup(UKUITaskGroup *group)
{

    Q_INIT_RESOURCE(qml);

    m_group = group;

    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    QSizePolicy sizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setSizePolicy(sizePolicy);
    setWindowIcon(getWindowIcon());
    setWindowTitle("ukui-panel wayland preview");

    qmlRegisterType<IconTheme>("org.ukui.panel.core", 1, 0, "IconTheme");
    if (m_group->plugin()->panel()->isHorizontal()) {
        setLayout(new QHBoxLayout);
    } else {
        setLayout(new QVBoxLayout);
    }
    this->setAttribute(Qt::WA_TranslucentBackground);
    layout()->setSpacing(0);
    layout()->setMargin(0);

    //wayland resource
    m_waylandSource = new WaylandSource(this);

    m_hideTimer.setSingleShot(true);
    m_hideTimer.setInterval(400);
    connect(&m_hideTimer, &QTimer::timeout, this, &WaylandPreviewPopup::delayHidePopup);

}

WaylandPreviewPopup::~WaylandPreviewPopup()
{
}

void WaylandPreviewPopup::addWaylandPreviewToPopup(QList<qint64> windowIdList)
{
    if (this->layout()->count() > 0) {
        removeAllWidgets();
    }
    m_widget = new QWidget(this);
    m_widget->setAttribute(Qt::WA_TranslucentBackground);
    if (m_group->plugin()->panel()->isHorizontal()) {
        m_widget->setLayout(new QHBoxLayout);
    } else {
        m_widget->setLayout(new QVBoxLayout);
    }

    for (int i = 0; i < windowIdList.size(); i++) {
        QUuid uuid = m_waylandSource->getUuidFromWid(windowIdList.at(i));
//        if (m_waylandWidgetHash.keys().contains(uuid)) {
//            continue;
//        }
        waylandPreviewAdded(uuid);
    }

    this->layout()->addWidget(m_widget);

    if (m_group->plugin()->panel()->isHorizontal()) {
        this->setFixedSize(windowIdList.size() * WAYLAND_PREVIEW_WIDTH, WAYLAND_PREVIEW_HEIGHT);
        int screenwidth = QGuiApplication::screens().at(0)->geometry().width();
        if (this->width() > screenwidth) {
            this->setFixedWidth(screenwidth);
        }
    } else {
        this->setFixedSize(WAYLAND_PREVIEW_WIDTH, windowIdList.size() * WAYLAND_PREVIEW_HEIGHT);
        if (this->height() > QGuiApplication::screens().at(0)->geometry().height()) {
            this->setFixedHeight(QGuiApplication::screens().at(0)->geometry().height());
        }
    }
}

void WaylandPreviewPopup::waylandPreviewAdded(QUuid uuid)
{
    //wayland preview
    m_waylandPreview = new QQuickView(this->windowHandle());
    m_waylandPreview->rootContext()->setContextProperty("waylandPreview", this);
    m_waylandPreview->setSource(QUrl("qrc:/qml/WaylandPreviewItem.qml"));
    m_waylandPreview->setResizeMode(QQuickView::SizeRootObjectToView);
    QSurfaceFormat surfaceFormat;
    surfaceFormat.setDepthBufferSize(24);
    surfaceFormat.setStencilBufferSize(8);
    surfaceFormat.setAlphaBufferSize(8);//设置透明通道位数
    m_waylandPreview->setFormat(surfaceFormat);
    m_waylandPreview->setClearBeforeRendering(true);

    //wayland preview Item. For connecting qml signals
    m_waylandPreviewItem = m_waylandPreview->rootObject();
    QObject::connect(m_waylandPreviewItem, SIGNAL(sendUuid(QString)), this, SLOT(activeApplication(QString)));
    QObject::connect(m_waylandPreviewItem, SIGNAL(enterWlPreview()), this, SLOT(keepShow()));
    QObject::connect(m_waylandPreviewItem, SIGNAL(leaveWlPreview()), this, SLOT(keepLeave()));
    QObject::connect(m_waylandPreviewItem, SIGNAL(sendRightButtonClicked(QString)), this, SLOT(rightButtonMenu(QString)));

    //wayland preview widget
    m_waylandPreviewWidget = QWidget::createWindowContainer(m_waylandPreview, this);
    m_waylandRecl = m_waylandPreviewItem->findChild<QObject *>("waylandThumbnail");
    m_waylandRecl->setProperty("windowUuid", uuid);
    m_waylandWidgetHash.insert(uuid, m_waylandPreviewWidget);
    m_widget->layout()->addWidget(m_waylandPreviewWidget);
}

void WaylandPreviewPopup::removeWaylandPreFromPopup(qint64 windowId)
{
    QUuid uuid = m_waylandSource->getUuidFromWid(windowId);
    waylandPreviewRemove(uuid);

}

void WaylandPreviewPopup::waylandPreviewRemove(QUuid uuid)
{
    QWidget *waylandwidget = m_waylandWidgetHash.value(uuid);
    this->layout()->removeWidget(waylandwidget);
    waylandwidget->deleteLater();
}

void WaylandPreviewPopup::removeAllWidgets()
{
    if (m_widget) {
        this->layout()->removeWidget(m_widget);
        QHBoxLayout *hLayout = dynamic_cast<QHBoxLayout*>(m_widget->layout());
        QVBoxLayout *vLayout = dynamic_cast<QVBoxLayout*>(m_widget->layout());
        if (hLayout != NULL) {
            hLayout->deleteLater();
            hLayout = NULL;
        }
        if (vLayout != NULL) {
            vLayout->deleteLater();
            vLayout = NULL;
        }
        m_widget->deleteLater();
        m_widget = NULL;
    }
}

QIcon WaylandPreviewPopup::getWindowIcon()
{
    return WindowManager::getWindowIcon(m_group->sdkWindowId());
}

QString WaylandPreviewPopup::getWindowTitle()
{
    return WindowManager::getWindowTitle(m_group->sdkWindowId());
}

void WaylandPreviewPopup::show()
{
    m_isHiden = false;
    emit hideStatusChanged();

    QWidget::show();
    kdk::WindowManager::setSkipSwitcher(this->windowHandle(), true);
    kdk::WindowManager::setSkipTaskBar(this->windowHandle(), true);
    setPopupGeometry();
}

void WaylandPreviewPopup::hide()
{
    m_isHiden = true;
    emit hideStatusChanged();

    qDebug() << __func__;
    if (!m_isKeepShow) {
        kdk::WindowManager::closeWindow(m_waylandSource->m_popupWinId);
    }

    if (m_waylandSource->m_popupWinIdList.size() > 1) {
        //more than one preview is showing, and their titles are different. Need to close them all.
        for (int i = 0; i < m_waylandSource->m_popupWinIdList.size(); i++) {
            kdk::WindowManager::closeWindow(m_waylandSource->m_popupWinIdList.at(i));
        }
    }
}

void WaylandPreviewPopup::keepShow()
{
    if (m_hideTimer.isActive()) {
        m_hideTimer.stop();
    }
    m_isKeepShow = true;
}

void WaylandPreviewPopup::keepLeave()
{
    m_isKeepShow = false;
    m_hideTimer.start();
}

void WaylandPreviewPopup::delayHidePopup()
{
    hide();
}

void WaylandPreviewPopup::rightButtonMenu(QString uuid)
{
    qDebug() << __func__;
    m_isKeepShow = true;
    m_previewWinId = m_waylandSource->getWinIdFromUuid(uuid);
    WindowInfo info = WindowManager::getwindowInfo(m_previewWinId);

    QMenu * menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    /* 对应预览图右键功能 关闭 还原 最大化  最小化 置顶 取消置顶*/
    QAction *close = menu->addAction(QIcon::fromTheme("window-close-symbolic"), tr("close"));
    QAction *restore = menu->addAction(QIcon::fromTheme("window-restore-symbolic"), tr("restore"));
    QAction *maxim = menu->addAction(QIcon::fromTheme("window-maximize-symbolic"), tr("maximaze"));
    maxim->setEnabled(!info.isMaximized());
    QAction *minim = menu->addAction(QIcon::fromTheme("window-minimize-symbolic"), tr("minimize"));
    QAction *above = menu->addAction(QIcon::fromTheme("ukui-fixed-symbolic"), tr("above"));
    QAction *clear = menu->addAction(QIcon::fromTheme("ukui-unfixed-symbolic"), tr("clear"));

    connect(close, SIGNAL(triggered()), this, SLOT(closeApplication()));
    connect(restore, SIGNAL(triggered()), this, SLOT(deMaximizeApplication()));
    connect(maxim, SIGNAL(triggered()), this, SLOT(maximizeApplication()));
    connect(minim, SIGNAL(triggered()), this, SLOT(minimizeApplication()));
    connect(above, SIGNAL(triggered()), this, SLOT(setWindowKeepAbove()));
    connect(clear, SIGNAL(triggered()), this, SLOT(setWindowClearAbove()));
    above->setEnabled(!info.isKeepAbove());
    clear->setEnabled(info.isKeepAbove());
    menu->exec(cursor().pos());
    menu->show();
    QObject::connect(menu, &QMenu::destroyed, this, [&](){
        m_isKeepShow = false;
    });

}

void WaylandPreviewPopup::activeApplication(QString uuid)
{
    qDebug() << __func__ << uuid;
    qint64 winId = m_waylandSource->getWinIdFromUuid(uuid);
    WindowInfo info = WindowManager::getwindowInfo(winId);
    WindowManager::activateWindow(winId);

    this->hide();
}

void WaylandPreviewPopup::closeApplication()
{
    WindowManager::closeWindow(m_previewWinId);
    hide();
}

void WaylandPreviewPopup::deMaximizeApplication()
{
    WindowManager::activateWindow(m_previewWinId);
    hide();
}

void WaylandPreviewPopup::maximizeApplication()
{
    WindowManager::maximizeWindow(m_previewWinId);
    hide();
}

void WaylandPreviewPopup::minimizeApplication()
{
    WindowManager::minimizeWindow(m_previewWinId);
    hide();
}

void WaylandPreviewPopup::setWindowKeepAbove()
{
    WindowManager::activateWindow(m_previewWinId);
    WindowManager::keepWindowAbove(m_previewWinId);
    hide();
}

void WaylandPreviewPopup::setWindowClearAbove()
{
    WindowManager::keepWindowAbove(m_previewWinId);
    hide();
}

void WaylandPreviewPopup::setPopupGeometry()
{
    int previewPosition = 0;

    if (m_group->plugin()->panel()->isHorizontal()) {
        if (this->size().width()/2 < QCursor::pos().x()) {
            previewPosition = 0 - this->size().width()/2 + m_group->plugin()->panel()->panelSize()/2;
        } else {
            previewPosition = 0 -(QCursor::pos().x() + m_group->plugin()->panel()->panelSize()/2);
        }
        QRect rect = calculatePopupWindowPos(m_group->mapToGlobal(QPoint(previewPosition,0)), this->size());
        kdk::WindowManager::setGeometry(this->windowHandle(), rect);
    } else {
        if (this->size().height()/2 < QCursor::pos().y()) {
            previewPosition = 0 - this->size().height()/2 + m_group->plugin()->panel()->panelSize()/2;
        } else {
            previewPosition = 0 -(QCursor::pos().y() + m_group->plugin()->panel()->panelSize()/2);
        }
        QRect rect = calculatePopupWindowPos(m_group->mapToGlobal(QPoint(previewPosition,0)), this->size());
        kdk::WindowManager::setGeometry(this->windowHandle(), rect);
    }
}

QRect WaylandPreviewPopup::calculatePopupWindowPos(QPoint const & absolutePos, QSize const & windowSize) const
{
    int margin = 8;
    int panelsize = m_group->plugin()->panel()->panelSize();
    QRect currentScreenGeometry = QGuiApplication::screens().at(0)->geometry();

    QRect rect = m_group->plugin()->panel()->calculatePopupWindowPos(absolutePos, windowSize);

    int x = rect.x(), y = rect.y();
    switch (m_group->plugin()->panel()->position())
    {
    case IUKUIPanel::PositionTop:
        y = rect.y() + margin;
        break;

    case IUKUIPanel::PositionBottom:
        y = currentScreenGeometry.height() - panelsize - (this->height()) - margin;
        break;

    case IUKUIPanel::PositionLeft:
        x = rect.x() + margin;
        break;

    case IUKUIPanel::PositionRight:
        x = currentScreenGeometry.width() - panelsize - this->width() - margin;
        break;
    }
    QRect res(QPoint(x, y), windowSize);
    return res;
}
