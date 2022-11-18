/* BEGIN_COMMON_COPYRIGHT_HEADER
 * (c)LGPL2+
 *
 * Copyright: 2011 Razor team
 *            2014 LXQt team
 * Authors:
 *   Alexander Sokoloff <sokoloff.a@gmail.com>
 *   Maciej Płaza <plaza.maciej@gmail.com>
 *   Kuzma Shapran <kuzma.shapran@gmail.com>
 *
 * Copyright: 2019 Tianjin KYLIN Information Technology Co., Ltd. *
 *
 * This program or library is free software; you can redistribute it
 * and/or modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.

 * You should have received a copy of the GNU Lesser General
 * Public License along with this library; if not, write to the
 * Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301 USA
 *
 * END_COMMON_COPYRIGHT_HEADER */

#include "ukuitaskgroup.h"
#include "ukuitaskbar.h"

#include <QDebug>
#include <QMimeData>
#include <QFocusEvent>
#include <QDragLeaveEvent>
#include <QStringBuilder>
#include <QMenu>
#include <KF5/KWindowSystem/KWindowSystem>
#include <functional>
#include <QProcess>

#include <QtX11Extras/QX11Info>
#include <X11/Xlib.h>
#include <X11/Xutil.h>

#include <QLabel>
#include <QScrollBar>

#include <qmainwindow.h>
#include <QWidget>
#include <QDesktopWidget>
#include "../panel/iukuipanelplugin.h"
#include <QSize>
#include <XdgIcon>
#include <XdgDesktopFile>
#include <QMessageBox>
#include "../panel/customstyle.h"
#define UKUI_PANEL_SETTINGS "org.ukui.panel.settings"
#define PANELPOSITION       "panelposition"

#define UKUI_PANEL_DAEMON           "org.ukui.panel.daemon"
#define UKUI_PANEL_DAEMON_PATH      "/convert/desktopwid"
#define UKUI_PANEL_DAEMON_INTERFACE "org.ukui.panel.daemon"
#define UKUI_PANEL_DAEMON_METHOD    "WIDToDesktop"


#define WAYLAND_GROUP_HIDE     0
#define WAYLAND_GROUP_ACTIVATE 1
#define WAYLAND_GROUP_CLOSE    2
#define PREVIEW_WINDOW_WIDTH 420
#define PREVIEW_WINDOW_HEIGHT 264


UKUITaskGroup::UKUITaskGroup(QuickLaunchAction * act, IUKUIPanelPlugin * plugin, UKUITaskBar * parent)
    : UKUITaskButton(act, plugin, parent),
      m_plugin(plugin),
      m_act(act),
      m_parent(parent)
{
    m_statFlag = false;
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setAcceptDrops(true);
    /*设置快速启动栏的按键不接受焦点*/
    setFocusPolicy(Qt::NoFocus);
    setAutoRaise(true);

    setDefaultAction(m_act);
    m_act->setParent(this);

    /*设置快速启动栏的菜单项*/
    const QByteArray id(UKUI_PANEL_SETTINGS);
    m_gsettings = new QGSettings(id);
    toDoModifyQuicklaunchMenuAction(true);
    connect(m_gsettings, &QGSettings::changed, this, [=] (const QString &key){
                if(key==PANELPOSITION){
                    toDoModifyQuicklaunchMenuAction(true);
                }
            });
    setContextMenuPolicy(Qt::CustomContextMenu);
    setIconSize(QSize(m_plugin->panel()->iconSize(), m_plugin->panel()->iconSize()));

    m_fileName=act->m_settingsMap["desktop"];
    this->setStyle(new CustomStyle());
}


UKUITaskGroup::UKUITaskGroup(const QString &groupName, WId window, UKUITaskBar *parent)
    : UKUITaskButton(window, parent, parent),
    m_groupName(groupName),
    m_popup(new UKUIGroupPopup(this)),
    m_preventPopup(false),
    m_singleButton(true),
    m_timer(new QTimer(this)),
    m_widget(NULL),
    m_parent(parent),
    m_isWaylandGroup(false)
{
    Q_ASSERT(parent);
    m_scrollArea = NULL;
    m_taskGroupStatus = NORMAL;

    initDesktopFileName(window);

    initActionsInRightButtonMenu();
    refreshIconsGeometry();
    getThumbnailIfAvailable();

    connect(this, SIGNAL(clicked(bool)), this, SLOT(onClicked(bool)));
    connect(KWindowSystem::self(), SIGNAL(activeWindowChanged(WId)), this, SLOT(onActiveWindowChanged(WId)));
    connect(parent, &UKUITaskBar::refreshIconGeometry, this, &UKUITaskGroup::refreshIconsGeometry);
    connect(parent, &UKUITaskBar::buttonStyleRefreshed, this, &UKUITaskGroup::setToolButtonsStyle);
    connect(parent, &UKUITaskBar::showOnlySettingChanged, this, &UKUITaskGroup::refreshVisibility);
    connect(parent, &UKUITaskBar::popupShown, this, &UKUITaskGroup::groupPopupShown);
    m_timer->setTimerType(Qt::PreciseTimer);
    connect(m_timer, SIGNAL(timeout()), SLOT(timeout()));
}

UKUITaskGroup::UKUITaskGroup(const QString & iconName, const QString & caption, WId window, UKUITaskBar *parent) :
    UKUITaskButton(iconName, caption, window, parent, parent),
    m_timer(new QTimer(this)),
    m_popup(new UKUIGroupPopup(this)),
    m_preventPopup(false),
    m_widget(NULL),
    m_singleButton(false),
    m_isWaylandGroup(true)
{
    Q_ASSERT(parent);
    m_iconName=iconName;
    m_taskGroupStatus = NORMAL;
    m_isWinActivate = true;
    setIcon(QIcon::fromTheme(iconName));
    connect(this, SIGNAL(clicked(bool)), this, SLOT(onClicked(bool)));
    connect(parent, &UKUITaskBar::buttonStyleRefreshed, this, &UKUITaskGroup::setToolButtonsStyle);
    //connect(parent, &UKUITaskBar::showOnlySettingChanged, this, &UKUITaskGroup::refreshVisibility);
    connect(parent, &UKUITaskBar::popupShown, this, &UKUITaskGroup::groupPopupShown);
    m_timer->setTimerType(Qt::PreciseTimer);
    connect(m_timer, SIGNAL(timeout()), SLOT(timeout()));
    getThumbnailIfAvailable();
}

UKUITaskGroup::~UKUITaskGroup()
{
}

void UKUITaskGroup::setSystemStyle()
{
    QPalette pal = this->palette();
    QColor col = pal.color(QPalette::Active, QPalette::BrightText);
    col.setAlphaF(0.13);
    pal.setColor(QPalette::Button, col);
    this->setPalette(pal);
}

void UKUITaskGroup::getThumbnailIfAvailable()
{

    QString filename = QString::fromLocal8Bit(PANEL_CONFIG_PATH);
    QSettings settings(filename, QSettings::IniFormat);
    settings.setIniCodec("UTF-8");
    settings.beginGroup("Thumbnail");
    m_isThumbnailAvailable = settings.value("thumbnailAvailable").toBool();
    settings.endGroup();
    settings.sync();

}
void UKUITaskGroup::initDesktopFileName(int window) {
    QDBusInterface iface(UKUI_PANEL_DAEMON,
                         UKUI_PANEL_DAEMON_PATH,
                         UKUI_PANEL_DAEMON_INTERFACE,
                         QDBusConnection::sessionBus());
    QDBusReply<QString> reply = iface.call(UKUI_PANEL_DAEMON_METHOD, window);
    QString processExeName = reply.value();
    if (!processExeName.isEmpty()) {
        m_fileName = processExeName;
    }
}

void UKUITaskGroup::initActionsInRightButtonMenu(){
    if (m_fileName.isEmpty()) return;
    const auto url=QUrl(m_fileName);
    QString fileName(url.isLocalFile() ? url.toLocalFile() : url.url());
    XdgDesktopFile xdg;
    if (xdg.load(fileName)) {
        m_act = new QuickLaunchAction(&xdg, this);
        setGroupIcon(m_act->getIconfromAction());
    }
}


void UKUITaskGroup::contextMenuEvent(QContextMenuEvent *event)
{
    setPopupVisible(false, true);
    m_preventPopup = true;

    QMenu * menu = new QMenu(tr("Group"));
    menu->setAttribute(Qt::WA_DeleteOnClose);
    if (!m_fileName.isEmpty() && !m_isWaylandGroup) {
        menu->addAction(m_act);
        menu->addActions(m_act->addtitionalActions());
        QAction *m_deleteAct = menu->addAction(QIcon::fromTheme("ukui-unfixed-symbolic"), tr("delete from taskbar"));
        connect(m_deleteAct, SIGNAL(triggered()), this, SLOT(RemovefromTaskBar()));
        QAction *mAddAct = menu->addAction(QIcon::fromTheme("ukui-fixed-symbolic"), tr("add to taskbar"));
        connect(mAddAct, SIGNAL(triggered()), this, SLOT(AddtoTaskBar()));
        if (m_existSameQckBtn) {
            menu->removeAction(mAddAct);
        } else {
            menu->removeAction(m_deleteAct);
        }
    }
    menu->addSeparator();
    QAction *mCloseAct = menu->addAction(QIcon::fromTheme("application-exit-symbolic"), tr("close"));
    connect(mCloseAct, SIGNAL(triggered()), this, SLOT(closeGroup()));
    connect(menu, &QMenu::aboutToHide, [this] {
                m_preventPopup = false;
            });
    menu->setGeometry(plugin()->panel()->calculatePopupWindowPos(mapToGlobal(event->pos()), menu->sizeHint()));
    plugin()->willShowWindow(menu);
    menu->show();
}
void UKUITaskGroup::RemovefromTaskBar()
{
    emit WindowRemovefromTaskBar(m_fileName);
}
void UKUITaskGroup::AddtoTaskBar()
{
    emit WindowAddtoTaskBar(groupName());
}
/************************************************

 ************************************************/
void UKUITaskGroup::closeGroup()
{
    if (m_isWaylandGroup) {
        closeGroup_wl();
        return;
    }
#if (QT_VERSION < QT_VERSION_CHECK(5,7,0))
    for(auto it=m_buttonHash.begin();it!=m_buttonHash.end();it++)
    {
    UKUITaskWidget *button =it.value();
  if (button->isOnDesktop(KWindowSystem::currentDesktop()))
            button->closeApplication();
    }
#else
    for (UKUITaskButton *button : qAsConst(m_buttonHash) ) {
        if (button->isOnDesktop(KWindowSystem::currentDesktop())) {
            button->closeApplication();
        }
    }
#endif
}

/************************************************

 ************************************************/
UKUITaskButton * UKUITaskGroup::addWindow(WId id)
{
    if (m_buttonHash.contains(id)) {
        return m_buttonHash.value(id);
    }
    UKUITaskButton *btn = new UKUITaskButton(id, parentTaskBar(), m_popup);
    btn->setTaskButtonVisible(false);
    m_buttonHash.insert(id, btn);
    m_popup->addWindow(id,parentTaskBar());
//    m_popup->layout()->addWidget(taskwidget);
//    connect(taskwidget, SIGNAL(clicked()), this, SLOT(onChildButtonClicked()));
//    connect(taskwidget, SIGNAL(windowMaximize()), this, SLOT(onChildButtonClicked()));
    refreshVisibility();
    changeTaskButtonStyle();

    update();

    return btn;
}

/*changeTaskButtonStyle in class UKUITaskGroup not class UKUITaskButton
 * because class UKUITaskButton can not get m_buttonHash.size
 */
void UKUITaskGroup::changeTaskButtonStyle()
{
        this->setStyle(new CustomStyle());
}


void UKUITaskGroup::onActiveWindowChanged(WId window)
{
    UKUITaskButton *button = m_buttonHash.value(window, nullptr);
    for (UKUITaskButton *btn : qAsConst(m_buttonHash))
        btn->setChecked(false);

    if (button)
    {
        button->setChecked(true);
        if (button->hasUrgencyHint())
            button->setUrgencyHint(false);
    }
    setChecked(nullptr != button);
}

/************************************************

 ************************************************/
void UKUITaskGroup::onDesktopChanged()
{
    refreshVisibility();
    changeTaskButtonStyle();

}

/************************************************

 ************************************************/
void UKUITaskGroup::onWindowRemoved(WId window)
{
    m_popup->onWindowRemoved(window);
    if (m_buttonHash.contains(window)) {
        UKUITaskButton *button = m_buttonHash.value(window);
        m_buttonHash.remove(window);
        if (m_visibleHash.contains(window)) {
            m_visibleHash.remove(window);
        }
        button->deleteLater();
        if (isLeaderWindow(window)) {
            setLeaderWindow(m_buttonHash.begin().key());
        }
        if (m_buttonHash.count()) {
            if(!m_popup->isVisible()) {
                refreshVisibility();
            }
        } else {
            if (isVisible()) {
                emit visibilityChanged(false);
            }
            hide();
            emit groupBecomeEmpty(groupName());
        }
        changeTaskButtonStyle();
    }
    update();
}

/************************************************

 ************************************************/
void UKUITaskGroup::onChildButtonClicked()
{
    setPopupVisible(false, true);
    m_taskGroupStatus = NORMAL;
    update();
}

/************************************************

 ************************************************/
Qt::ToolButtonStyle UKUITaskGroup::popupButtonStyle() const
{
    // do not set icons-only style in the buttons in the group,
    // as they'll be indistinguishable
    const Qt::ToolButtonStyle style = toolButtonStyle();
    return style == Qt::ToolButtonIconOnly ? Qt::ToolButtonTextBesideIcon : style;
}

/************************************************

 ************************************************/
void UKUITaskGroup::setToolButtonsStyle(Qt::ToolButtonStyle style)
{
    setToolButtonStyle(style);

//    const Qt::ToolButtonStyle styleInPopup = popupButtonStyle();
//    for (auto & button : m_buttonHash)
//    {
//        button->setToolButtonStyle(styleInPopup);
//    }
}

/************************************************

 ************************************************/
int UKUITaskGroup::buttonsCount() const
{
    return m_buttonHash.count();
}

void UKUITaskGroup::initVisibleHash()
{
   /* for (UKUITaskButtonHash::const_iterator it = m_buttonHash.begin();it != m_buttonHash.end();it++)
    {
        if (m_visibleHash.contains(it.key())) continue;
        if (it.value()->isVisibleTo(m_popup))
            m_visibleHash.insert(it.key(), it.value());
    }*/
}

/************************************************

 ************************************************/
int UKUITaskGroup::visibleButtonsCount() const
{
    int i = 0;
#if (QT_VERSION < QT_VERSION_CHECK(5,7,0))
    for (auto it=m_buttonHash.begin();it!=m_buttonHash.end();it++)
     {
        UKUITaskWidget *btn=it.value();
        if (btn->isVisibleTo(m_popup))
            i++;
    }
#else
    for (UKUITaskButton *btn : qAsConst(m_buttonHash)) {
        if (btn->isVisibleTo(m_popup)) {
            i++;
        }
    }
#endif
    return i;
}

/************************************************

 ************************************************/
void UKUITaskGroup::draggingTimerTimeout()
{
    if (m_singleButton) {
        setPopupVisible(false);
    }
}

void UKUITaskGroup::reShow(bool flag)
{
//    m_popup->setKeepShow(flag);
}

void UKUITaskGroup::reLeave(bool flag)
{
//    m_popup->setKeepLeave(flag);
}

/************************************************

 ************************************************/
void UKUITaskGroup::onClicked(bool)
{
    if (m_isWaylandGroup) {
        winClickActivate_wl(!m_isWinActivate);
        return;
    }
    if (1 == m_visibleHash.size()) {
        return singleWindowClick(m_visibleHash.begin().key());
    }
    if (m_popup->isVisible()) {
        if(HOVER == m_taskGroupStatus) {
            m_taskGroupStatus = NORMAL;
            return;
        } else {
            m_popup->hide();
            return;
        }
    } else {
        showPreviewMode();
    }
    m_taskGroupEvent = OTHEREVENT;
    if (m_timer->isActive()) {
       m_timer->stop();
    }
}


void UKUITaskGroup::singleWindowClick(WId id)
{
    bool isMinimized = KWindowInfo(id,NET::WMState | NET::XAWMState).isMinimized();
    bool isFocused = (NET::Focused == (KWindowInfo(id,NET::WMState).state()&NET::Focused));

    if (!isFocused || isMinimized) {
        if (m_popup->isVisible()) {
            m_popup->hide();
        }
        KWindowSystem::forceActiveWindow(id);
    } else {
        KWindowSystem::minimizeWindow(id);
        if (m_popup->isVisible()) {
            m_popup->hide();
        }
    }

    m_taskGroupEvent = OTHEREVENT;
    if (m_timer->isActive()) {
       m_timer->stop();
    }
}

void UKUITaskGroup::recalculateFrameIfVisible()
{
    if (m_popup->isVisible()) {
        recalculateFrameSize();
        if (plugin()->panel()->position() == IUKUIPanel::PositionBottom) {
            recalculateFramePosition();
        }
    }
}

void UKUITaskGroup::setAutoRotation(bool value, IUKUIPanel::Position position)
{
//    for (QWidget *button : qAsConst(m_buttonHash))
//        button->setAutoRotation(false, position);

    //UKUITaskWidget::setAutoRotation(value, position);
}

void UKUITaskGroup::refreshVisibility()
{
    bool will = false;
    UKUITaskBar const * taskbar = parentTaskBar();
    const int showDesktop = taskbar->showDesktopNum();

    for(UKUITaskButtonHash::const_iterator i=m_buttonHash.begin(); i!=m_buttonHash.end(); i++) {
        UKUITaskButton * btn=i.value();
        bool visible = btn->isOnDesktop(0 == showDesktop ? KWindowSystem::currentDesktop() : showDesktop);
        btn->setVisible(visible);
        if (btn->isVisibleTo(m_popup) && !m_visibleHash.contains(i.key())) {
            m_visibleHash.insert(i.key(), i.value());
        } else if (!btn->isVisibleTo(m_popup) && m_visibleHash.contains(i.key())) {
                    m_visibleHash.remove(i.key());
        }
        will |= visible;
    }
    setLeaderWindow(m_visibleHash.begin().key());
    bool is = isVisible();
  //  emit groupVisible(groupName(), will);
   // else setVisible(will);
  //  will &= this->isVisible();
    setVisible(will);
    if (this->m_existSameQckBtn) {
        m_qckLchBtn->setHidden(will);
    }
    if (!m_popup->isVisible()) {
        recalculateFrameIfVisible();
    }

    if (is != will) {
        emit visibilityChanged(will);
    }
}

/************************************************

 ************************************************/
QMimeData * UKUITaskGroup::mimeData()
{
    QMimeData *mimedata = new QMimeData;
    QByteArray byteArray;
    QDataStream stream(&byteArray, QIODevice::WriteOnly);
    stream << groupName();
    mimedata->setData(mimeDataFormat(), byteArray);
    return mimedata;
}

/************************************************

 ************************************************/
void UKUITaskGroup::setPopupVisible(bool visible, bool fast)
{
    if (!m_statFlag) {
        return;
    }
    if (visible && !m_preventPopup) {
//        QTimer::singleShot(400, this,SLOT(showPreviewMode()));
        showPreviewMode();
        /* for origin preview
        plugin()->willShowWindow(m_popup);
        m_popup->show();
        qDebug()<<"setPopupVisible ********";
        emit popupShown(this);*/
    } else {
        m_popup->hide(fast);
    }
}

void UKUITaskGroup::refreshIconsGeometry()
{
    float scale = qApp->devicePixelRatio();
    QRect rect = geometry();
    rect.moveTo(mapToGlobal(QPoint(0, 0)).x() * scale, mapToGlobal(QPoint(0, 0)).y() * scale);
    if (m_singleButton) {
        refreshIconGeometry(rect);
        return;
    }

    for(UKUITaskButton *btn : qAsConst(m_buttonHash)) {
        btn->refreshIconGeometry(rect);
    }
}

QSize UKUITaskGroup::recalculateFrameSize()
{
    int height = 120;
    m_popup->setMaximumHeight(1000);
    m_popup->setMinimumHeight(0);

    int hh = recalculateFrameWidth();
    m_popup->setMaximumWidth(hh);
    m_popup->setMinimumWidth(0);

    QSize newSize(hh, height);
    m_popup->resize(newSize);

    return newSize;
}

int UKUITaskGroup::recalculateFrameWidth() const
{
    const QFontMetrics fm = fontMetrics();
    int max = 100 * fm.width (' '); // elide after the max width
    int txtWidth = 0;
//    for (UKUITaskButton *btn : qAsConst(m_buttonHash))
//        txtWidth = qMax(fm.width(btn->text()), txtWidth);
    return iconSize().width() + qMin(txtWidth, max) + 30/* give enough room to margins and borders*/;

}

QPoint UKUITaskGroup::recalculateFramePosition()
{
    // Set position
    int x_offset = 0, y_offset = 0;
    switch (plugin()->panel()->position()) {
        case IUKUIPanel::PositionTop:
            y_offset += height();
            break;
        case IUKUIPanel::PositionBottom:
            y_offset = -120;
            break;
        case IUKUIPanel::PositionLeft:
            x_offset += width();
            break;
        case IUKUIPanel::PositionRight:
            x_offset = -recalculateFrameWidth();
            break;
    }

    QPoint pos = mapToGlobal(QPoint(x_offset, y_offset));
    m_popup->move(pos);

    return pos;
}

void UKUITaskGroup::leaveEvent(QEvent *event)
{
    //QTimer::singleShot(300, this,SLOT(mouseLeaveOut()));
    m_taskGroupEvent = LEAVEEVENT;
    if (!m_statFlag) {
        update();
        return;
    }
    m_event = event;
    if (m_timer->isActive()) {
        m_timer->stop();//stay time is no more than 400 ms need kill timer
    } else {
        if (!m_popup->geometry().contains(QCursor::pos())) {
            m_timer->start(0);
        }
    }
}

void UKUITaskGroup::enterEvent(QEvent *event)
{
    //QToolButton::enterEvent(event);
    m_taskGroupEvent = ENTEREVENT;
    if (!m_statFlag) {
        update();
        return;
    }
    m_event = event;
    m_timer->start(400);
}

void UKUITaskGroup::handleSavedEvent()
{
    if (m_draggging) {
        return;
    }
    if (!m_statFlag) {
        return;
    }

    if (m_statFlag ) {
        setPopupVisible(true);
    }
    m_taskGroupStatus = HOVER;
    repaint();
    QToolButton::enterEvent(m_event);
}

void UKUITaskGroup::dragEnterEvent(QDragEnterEvent *event)
{
    // only show the popup if we aren't dragging a taskgroup

    if (!event->mimeData()->hasFormat(mimeDataFormat())) {
        setPopupVisible(true);
    }
    UKUITaskButton::dragEnterEvent(event);
}

void UKUITaskGroup::mouseReleaseEvent(QMouseEvent *event)
{
    // only show the popup if we aren't dragging a taskgroup

    UKUITaskButton::mouseReleaseEvent(event);
}

/************************************************

 ************************************************/
void UKUITaskGroup::dragLeaveEvent(QDragLeaveEvent *event)
{
    // if draggind something into the taskgroup or the taskgroups' popup,
    // do not close the popup
    if (!m_draggging) {
        setPopupVisible(false);
    }
    UKUITaskButton::dragLeaveEvent(event);
}

void UKUITaskGroup::mouseMoveEvent(QMouseEvent* event)
{
    // if dragging the taskgroup, do not show the popup
    setPopupVisible(false, true);
    UKUITaskButton::mouseMoveEvent(event);
}

void UKUITaskGroup::dropEvent(QDropEvent *event)
{
    const auto urls = event->mimeData()->urls().toSet();
    qDebug()<<">>>>>>>>> urls:"<<urls;
    for (const QUrl &url : urls)
    {
        XdgDesktopFile xdg;
        QString urlName(url.isLocalFile() ? url.toLocalFile() : url.url());
        qDebug()<<"~~~~~~~~~~~~~~~~ urlname"<<urlName;
        QFileInfo ur(urlName);
        QString fileName("/usr/share/applications/");

        fileName.append(urlName.section('/', -1, -1));
        qDebug()<<">>>>>>>>>>>>>>> fileName:"<<fileName;
        fileName = m_parent->isComputerOrTrash(urlName);
        urlName = m_parent->isComputerOrTrash(urlName);

        if (m_parent->pubCheckIfExist(urlName)) return;
        if (m_parent->pubCheckIfExist(fileName)) return;
        if (m_parent->isDesktopFile(urlName)) {
            if (ur.isSymLink()){
                if (xdg.load(urlName) && xdg.isSuitable()) {
                   if (m_parent->pubCheckIfExist(xdg.fileName())) return;
                   m_parent->pubAddButton(new QuickLaunchAction(&xdg, this));
                }
            } else {
                if (xdg.load(fileName) && xdg.isSuitable()) {
                   if (m_parent->pubCheckIfExist(urlName)) return;
                   m_parent->pubAddButton(new QuickLaunchAction(&xdg, this));
                }
            }
//bxq        } else if (ur.exists() && ur.isExecutable() && !ur.isDir() || ur.isSymLink()) {
//            if (ur.size() <= 153600)
//                xdg.load(urlName);
//            taskbar->pubAddButton(new QuickLaunchAction(urlName, this));
//        } else if (ur.exists()) {
//            if (ur.size() <= 153600)
//                xdg.load(urlName);
//            taskbar->pubAddButton(new QuickLaunchAction(urlName, this));
//            //taskbar->pubAddButton(new QuickLaunchAction(urlName, urlName, "", this));
        } else {
            qWarning() << "XdgDesktopFile" << urlName << "is not valid";
            QMessageBox::information(this, tr("Drop Error"),
                                     tr("File/URL '%1' cannot be embedded into QuickLaunch for now").arg(urlName)
                                     );
        }
    }
    m_parent->pubSaveSettings();
    emit t_saveSettings();
    UKUITaskButton::dropEvent(event);
}
/************************************************

 ************************************************/
bool UKUITaskGroup::onWindowChanged(WId window, NET::Properties prop, NET::Properties2 prop2)
{ // returns true if the class is preserved
    bool needsRefreshVisibility{false};
    QVector<QWidget *> buttons;
    if (m_buttonHash.contains(window)) {
        buttons.append(m_buttonHash.value(window));
    }

    // If group is based on that window properties must be changed also on button group
    if (window == windowId()) {
        buttons.append(this);
    }

    if (!buttons.isEmpty()) {
        // if class is changed the window won't belong to our group any more
        if (parentTaskBar()->isGroupingEnabled() && prop2.testFlag(NET::WM2WindowClass)) {
            KWindowInfo info(window, 0, NET::WM2WindowClass);
            if (info.windowClassClass() != m_groupName) {
                onWindowRemoved(window);
                return false;
            }
        }

//        if (prop.testFlag(NET::WMVisibleName) || prop.testFlag(NET::WMName))
//            std::for_each(buttons.begin(), buttons.end(), std::mem_fn(&UKUITaskButton::updateText));

        // XXX: we are setting window icon geometry -> don't need to handle NET::WMIconGeometry
        // Icon of the button can be based on windowClass
//        if (prop.testFlag(NET::WMIcon) || prop2.testFlag(NET::WM2WindowClass))
//            std::for_each(buttons.begin(), buttons.end(), std::mem_fn(&UKUITaskButton::updateIcon));
        if (prop.testFlag(NET::WMIcon) || prop2.testFlag(NET::WM2WindowClass)){
            updateIcon();
            for(UKUITaskButtonHash::const_iterator i = m_visibleHash.begin(); i != m_visibleHash.end(); i++) {
                i.value()->updateIcon();
            }
        }

        if (prop.testFlag(NET::WMState)) {
            KWindowInfo info{window, NET::WMState};
            if (info.hasState(NET::SkipTaskbar)) {
                onWindowRemoved(window);
            }
//            std::for_each(buttons.begin(), buttons.end(), std::bind(&UKUITaskButton::setUrgencyHint, std::placeholders::_1, info.hasState(NET::DemandsAttention)));

        }
    }
    if (needsRefreshVisibility) {
        refreshVisibility();
    }
    if (!m_isShowByList) {
        m_allWidgetWidth = m_popup->width();
        m_allWidgetHeight = m_popup->height();
    }

    return true;
}

/************************************************

 ************************************************/
void UKUITaskGroup::groupPopupShown(UKUITaskGroup * const sender)
{
    //close all popups (should they be visible because of close delay)
    if (this != sender && isVisible()) {
            setPopupVisible(false, true/*fast*/);
    }
}

bool UKUITaskGroup::isSetMaxWindow()
{
    int iScreenWidth = QApplication::screens().at(0)->size().width();
    int iScreenHeight = QApplication::screens().at(0)->size().height();
    if ((iScreenWidth >= SCREEN_MID_WIDTH_SIZE)
       || ((iScreenWidth > SCREEN_MAX_WIDTH_SIZE)
           && (iScreenHeight > SCREEN_MAX_HEIGHT_SIZE))) {
        return true;
    } else {
        return false;
    }
}

void UKUITaskGroup::timeout()
{
    if (m_taskGroupEvent == ENTEREVENT) {
        if (m_timer->isActive()) {
            m_timer->stop();
        }
        handleSavedEvent();
    } else if(m_taskGroupEvent == LEAVEEVENT) {
        if (m_timer->isActive()) {
            m_timer->stop();
        }
        setPopupVisible(false);
        QToolButton::leaveEvent(m_event);
        m_taskGroupStatus = NORMAL;
        update();
    } else {
        setPopupVisible(false);
    }
}

void UKUITaskGroup::showPreviewMode()
{
    m_popup->showPreviewMode();

}

void UKUITaskGroup::setActivateState_wl(bool _state)
{
    m_isWinActivate = _state;
    m_taskGroupStatus = (_state ? HOVER : NORMAL);
    repaint();
}

void UKUITaskGroup::winClickActivate_wl(bool _getActive)
{
    QDBusMessage message = QDBusMessage::createSignal("/", "com.ukui.kwin", "request");
    QList<QVariant> args;
    quint32 m_wid=windowId();
    args.append(m_wid);
    args.append((_getActive ? WAYLAND_GROUP_ACTIVATE : WAYLAND_GROUP_HIDE));
    m_isWinActivate = _getActive;
    m_taskGroupStatus = (_getActive ? HOVER : NORMAL);
    repaint();
    message.setArguments(args);
    QDBusConnection::sessionBus().send(message);
}

QWidget * UKUITaskGroup::wl_addWindow(WId id)
{
    if (m_buttonHash.contains(id)) {
        return m_buttonHash.value(id);
    }
    UKUITaskButton *btn;
//    if (m_isWaylandGroup) {
//        btn = new UKUITaskButton(QString("kyiln-video"), id, parentTaskBar(), m_popup);
//        m_buttonHash.insert(id, btn);
//        return btn;
//    } else {
        btn = new UKUITaskButton(id, parentTaskBar(), m_popup);
//    }
    m_buttonHash.insert(id, btn);
    connect(btn, SIGNAL(clicked()), this, SLOT(onClicked(bool)));
    connect(btn, SIGNAL(windowMaximize()), this, SLOT(onChildButtonClicked()));

//    this->setStyle(new CustomStyle("taskbutton",true));
    return btn;
}

void UKUITaskGroup::closeGroup_wl()
{
    QDBusMessage message = QDBusMessage::createSignal("/", "com.ukui.kwin", "request");
    QList<QVariant> args;
    quint32 m_wid=windowId();
    args.append(m_wid);
    args.append(WAYLAND_GROUP_CLOSE);
    message.setArguments(args);
    QDBusConnection::sessionBus().send(message);
}

void UKUITaskGroup::wl_widgetUpdateTitle(QString caption)
{
    if (caption.isNull()) {
        return;
    }
    for (UKUITaskWidget *taskwidget : qAsConst(m_widgetHash) ) {
        taskwidget->wl_updateTitle(caption);
    }
}

void UKUITaskGroup::paintEvent(QPaintEvent *event)
{
    QToolButton::paintEvent(event);

    QStyleOption option;
    option.initFrom(this);
    QPainter painter(this);
    if(m_visibleHash.size() > 1) {
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setPen(QPen(option.palette.color(QPalette::Highlight), 4, Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(QPoint(option.rect.center().x() - 6, option.rect.bottomLeft().y() - 3),
                         QPoint(option.rect.center().x() + 6, option.rect.bottomLeft().y() - 3));
    } else if(m_visibleHash.size() == 1) {
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setPen(QPen(option.palette.color(QPalette::Highlight), 4, Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(QPoint(option.rect.center().x() - 2, option.rect.bottomLeft().y() - 3),
                         QPoint(option.rect.center().x() + 2, option.rect.bottomLeft().y() - 3));
    }
    return;
}
