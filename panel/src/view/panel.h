

#ifndef UKUI_PANEL_PANEL_H
#define UKUI_PANEL_PANEL_H

#include <QQuickView>
#include <QScreen>
#include <QRect>
#include <QTimer>
#include <widget-container-view.h>
#include <ini-config.h>
#include <widget-container.h>
#include <types.h>
#include <window-helper.h>
#include "screens-manager.h"
#include "general-config-define.h"

class QAction;

namespace UkuiPanel {

class Panel : public UkuiQuick::WidgetContainerView
{
    Q_OBJECT
    Q_PROPERTY(bool lockPanel READ lockPanel NOTIFY lockPanelChanged)
    Q_PROPERTY(bool enableCustomSize READ enableCustomSize NOTIFY enableCustomSizeChanged)
public:
    Panel(Screen *screen, const QString &id, QWindow *parent = nullptr);
    void setPanelScreen(Screen *screen);

    bool lockPanel() const;
    bool enableCustomSize() const;
    Q_INVOKABLE void customPanelSize(bool isAdd);
    Q_INVOKABLE void changeCursor(const QString &type);
    Q_INVOKABLE void changePanelPos(UkuiQuick::Types::Pos pos);

Q_SIGNALS:
    void lockPanelChanged();
    void enableCustomSizeChanged();

protected:
    bool event(QEvent *e) override;

private Q_SLOTS:
    void onScreenGeometryChanged(const QRect &geometry);
    void setPosition(UkuiQuick::Types::Pos position);
    void setPanelSize(int size);
    void setPanelPolicy(GeneralConfigDefine::PanelSizePolicy sizePolicy);
    void setAutoHide(bool autoHide);
    bool performHide();
    void performShow();

    void setLockPanel(bool locked, bool noEmit = false);
    // widget opt
    void widgetActionTriggered(const QAction *);
    void disableWidget(const QString &id, bool disable);
    void onContainerActiveChanged();

private:
    void initContainer();
    void loadContainerItem();
    void loadWidgetsConfig();
    void initWidgets();
    void updateGeometry();
    void refreshRect();

    void loadActions();
    void initSizeAction();
    void updateSizeAction();
    void initPositionAction();
    void updatePositionAction();
    void updateMask();

private:
    int m_panelSize {48};
    GeneralConfigDefine::PanelSizePolicy m_sizePolicy {GeneralConfigDefine::Small};
    QString m_id;
    UkuiQuick::IniConfig *m_config = nullptr;
    UkuiQuick::WidgetContainer* m_container = nullptr;

    QAction *m_sizeAction {nullptr};
    QAction *m_positionAction {nullptr};
    QAction *m_lockPanelAction {nullptr};
    QAction *m_autoHideAction {nullptr};
    QList<QAction*> m_widgetActions;
    QMap<int, QString> m_widgetMap;
    QStringList m_disabledWidgets;
    QList<int> m_widgetsOrder;

    bool m_autoHide = false;
    bool m_lockPanel = false;
    QTimer *m_hideTimer = nullptr;
    bool m_isHidden = false;
    UkuiQuick::WindowProxy *m_windowProxy = nullptr;
};

} // UkuiPanel

Q_DECLARE_METATYPE(QList<int>)

#endif //UKUI_PANEL_PANEL_H
