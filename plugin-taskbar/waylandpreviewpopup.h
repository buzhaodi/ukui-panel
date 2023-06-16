#ifndef WAYLANDPREVIEWPOPUP_H
#define WAYLANDPREVIEWPOPUP_H
//Qt
#include <QWidget>
#include <QMap>
#include <QtQuick/QQuickView>
//KDE
#include <KWayland/Client/plasmawindowmanagement.h>
#include <KWayland/Client/registry.h>
#include <KWayland/Client/connection_thread.h>
//SDK
#include <windowmanager/windowmanager.h>
//ukui-panel
#include "ukuitaskgroup.h"
#include "icontheme.h"

#define WAYLAND_PREVIEW_WIDTH  380
#define WAYLAND_PREVIEW_HEIGHT 220

class WaylandSource : public QObject
{
    Q_OBJECT
public:
    explicit WaylandSource(QObject *parent = nullptr);

    QUuid getUuidFromWid(qint64 winId);
    qint64 getWinIdFromUuid(QUuid uuid);
    WindowId m_popupWinId;
    QList<WindowId> m_popupWinIdList;


signals:

private:
    KWayland::Client::Registry *m_registry = nullptr;
    KWayland::Client::PlasmaWindowManagement *m_windowManagement = nullptr;
    KWayland::Client::ConnectionThread *m_connection = nullptr;

    QMap<qint32, QUuid> m_widToUuid;
};

class WaylandPreviewPopup : public QWidget
{
    Q_OBJECT
public:
    WaylandPreviewPopup(UKUITaskGroup *group);
    ~WaylandPreviewPopup();

    Q_INVOKABLE QIcon getWindowIcon();
    Q_INVOKABLE QString getWindowTitle();
    Q_PROPERTY(bool isWindowHide READ getWindowHideStatus NOTIFY hideStatusChanged);

    void addWaylandPreviewToPopup(QList<qint64> windowIdList);
    void removeWaylandPreFromPopup(qint64 windowId);
    void hide();
    void show();

private:
    UKUITaskGroup *m_group;
    QQuickView *m_waylandPreview;
    QWidget *m_waylandPreviewWidget;
    QObject *m_waylandPreviewItem;
    QObject *m_waylandRecl;
    WaylandSource *m_waylandSource;
    WindowId m_previewWinId;
    QHash<QUuid, QWidget*> m_waylandWidgetHash;
    QTimer m_hideTimer;
    QWidget *m_widget;
    bool m_isKeepShow = false;
    bool m_isHiden = true;


    void waylandPreviewAdded(QUuid uuid);
    void waylandPreviewRemove(QUuid uuid);
    void setPopupGeometry();
    void removeAllWidgets();
    bool getWindowHideStatus() {return m_isHiden;}
    QRect calculatePopupWindowPos(QPoint const & absolutePos, QSize const & windowSize) const;

private slots:
    void keepShow();
    void keepLeave();
    void activeApplication(QString uuid);
    void rightButtonMenu(QString uuid);
    void delayHidePopup();

    //rightButton click slot
    void closeApplication();
    void deMaximizeApplication();
    void maximizeApplication();
    void minimizeApplication();
    void setWindowKeepAbove();
    void setWindowClearAbove();

signals:
    void hideStatusChanged();

};

#endif // WAYLANDPREVIEWPOPUP_H
