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

#ifndef UKUITASKGROUP_H
#define UKUITASKGROUP_H


#include "../panel/iukuipanel.h"
#include "../panel/iukuipanelplugin.h"
#include "ukuitaskbar.h"
#include "ukuigrouppopup.h"
#include "ukuitaskwidget.h"
#include "ukuitaskbutton.h"
#include <KF5/KWindowSystem/kwindowsystem.h>
#include <QTimer>
#include <QScrollArea>
#include "../panel/pluginsettings.h"
#include <QAbstractButton>
#include <QApplication>
#include <QScreen>
//#include <Xlib.h>

#define MAX_SIZE_OF_Thumb   16777215

#define SCREEN_MAX_WIDTH_SIZE     1400
#define SCREEN_MAX_HEIGHT_SIZE    1050

#define SCREEN_MID_WIDTH_SIZE    1600

#define PREVIEW_SPACEING_WIDTH              8

#define ORG_UKUI_STYLE            "org.ukui.style"
#define STYLE_NAME                "styleName"

#define PANEL_CONFIG_PATH  "/usr/share/ukui/ukui-panel/panel-commission.ini"


class QVBoxLayout;
class IUKUIPanelPlugin;

class UKUIGroupPopup;
class UKUiMasterPopup;

class UKUITaskGroup: public UKUITaskButton
{
    Q_OBJECT

public:
    const int previewWindowWidth =  (QApplication::screens().at(0)->size().width() / 5);
    const int previewWindowHeight = (QApplication::screens().at(0)->size().height() / 5);
    bool m_statFlag = true;
    bool m_existSameQckBtn = false;
    UKUITaskGroup(const QString & groupName, const WindowId& window, UKUITaskBar * parent);
    UKUITaskGroup(QuickLaunchAction * act, IUKUIPanelPlugin * plugin, UKUITaskBar *parent);
    virtual ~UKUITaskGroup();
    QString groupName() const { return m_groupName; }

    int buttonsCount() const;
    int visibleSdkButtonsCount() const;
    void initVisibleHash();
    UKUITaskGroup* getOwnQckBtn() { return this->m_qckLchBtn; }

    UKUITaskButton * addWindow(const WindowId& id);

    bool onWindowChanged(const WindowId& window);
    Qt::ToolButtonStyle popupButtonStyle() const;
    void setToolButtonsStyle(Qt::ToolButtonStyle style);

    void setPopupVisible(bool visible = true, bool fast = false);

    void removeWidget();
    void removeSrollWidget();
    bool isSetMaxWindow();
    void showPreviewMode();
    void showAllWindowByList();//when number of window is more than 30,need show all window of app by a list
    void showAllWindowByThumbnail();//when number of window is no more than 30,need show all window of app by a thumbnail
    void singleWindowClick();  //delete?
    void singleSdkWindowClick();
    void VisibleWndRemoved(WId window);
    void setAutoRotation(bool value, IUKUIPanel::Position position);
    void setQckLchBtn(UKUITaskGroup *utgp) { if(m_statFlag) m_qckLchBtn = utgp; }
    UKUITaskGroup* getQckLchBtn() { return m_qckLchBtn; }

    void setActivateState_wl(bool _state);
    void wl_widgetUpdateTitle(QString caption);
    bool CheckifWaylandGroup() {return m_isWaylandGroup;}


public slots:
    void onWindowRemoved(const WindowId& window);
    void timeout();
    void onDesktopChanged();

protected:
    QMimeData * mimeData();

    void leaveEvent(QEvent * event);
    void enterEvent(QEvent * event);
    void dragEnterEvent(QDragEnterEvent * event);
    void dragLeaveEvent(QDragLeaveEvent * event);
    void contextMenuEvent(QContextMenuEvent * event);
    void mouseMoveEvent(QMouseEvent * event);
    void mouseReleaseEvent(QMouseEvent *event);
    int recalculateFrameWidth() const;

    void draggingTimerTimeout();
    void paintEvent(QPaintEvent *);

private slots:
    void onClicked(bool checked);
    void onChildButtonClicked();
    void onActiveWindowChanged(const WindowId& window);

    void closeGroup();
    void refreshIconsGeometry();
    void refreshSdkVisibility();
    void groupPopupShown(UKUITaskGroup* sender);
    void handleSavedEvent();
    void AddtoTaskBar();
    void RemovefromTaskBar();

signals:
    void groupBecomeEmpty(QString name);
    void groupHidden(QString name);
    void groupVisible(QString name, bool will);
    void visibilityChanged(bool visible);
    void popupShown(UKUITaskGroup* sender);
    void t_saveSettings();
    void WindowAddtoTaskBar(QString arg);
    void WindowRemovefromTaskBar(QString arg);

private:
    //bool isDesktopFile(QString urlName);
    UKUITaskBar * m_parent;
    UKUITaskGroup *m_qckLchBtn;
    void changeTaskButtonStyle();
    QString m_groupName;
    UKUIGroupPopup * m_popup;
    UKUITaskButtonHash m_buttonHash;//delete?
    UKUITaskButtonHash m_visibleHash;
    UKUISdkTaskButtonHash m_sdkButtonHash;
    UKUISdkTaskButtonHash m_sdkVisibleHash;
    UKUITaskWidgetHash m_widgetHash; //delete?
    UKUISdkTaskWidgetHash m_sdkWidgetHash;
    bool m_preventPopup;
    bool m_singleButton; //!< flag if this group should act as a "standard" button (no groupping or only one "shown" window in group)
    enum TaskGroupStatus{NORMAL, HOVER, PRESS};
    enum TaskGroupEvent{ENTEREVENT, LEAVEEVENT, OTHEREVENT};
    TaskGroupStatus m_taskGroupStatus;
    TaskGroupEvent  m_taskGroupEvent;
    QEvent * m_event;
    QTimer *m_timer;
    QSize recalculateFrameSize();
    QPoint recalculateFramePosition();
    void recalculateFrameIfVisible();
    void adjustPopWindowSize(int &changed, int &winWidth,int &winHeight, int &v_all);
    QString isComputerOrTrash(QString urlName);
    void initDesktopFileName(int window);  //delete?
    void initSdkDesktopFileName(const WindowId& window);
    void initActionsInRightButtonMenu();
    void badBackFunctionToFindDesktop();
    void setBackIcon();

    ///////////////////////////////
    // quicklaunch button
    QuickLaunchAction *m_act;
    IUKUIPanelPlugin * m_plugin;
    QAction *m_deleteAct;
    QMenu *m_menu;
    CustomStyle m_toolButtonStyle;
    QGSettings *m_gsettings;
    QGSettings *m_styleGSettings;

    bool m_isWaylandGroup;
    int m_allWidgetWidth = 0;
    int m_allWidgetHeight = 0;
    bool m_isShowByList = false;

    bool m_isThumbnailAvailable = false;
    void getThumbnailIfAvailable();

    void winClickActivate_wl(bool _getActive);
    void closeGroup_wl();
    void rightMenuCloseAction(QMenu *menu);

};

#endif // UKUITASKGROUP_H
