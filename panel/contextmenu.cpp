#include "contextmenu.h"
#include <QFileInfo>
#include <QProcess>
#include <KWindowSystem>

ContextMenu::ContextMenu(QWidget *parent) : QMenu(parent)
{
    const QByteArray id(PANEL_SETTINGS);
    if (QGSettings::isSchemaInstalled(PANEL_SETTINGS)) {
        m_gsettings = new QGSettings(id);
        m_gsettingsKeys = m_gsettings->keys();
    }
    //设置任务栏
    QAction *setPanel;
    setPanel = new QAction(this);
    setPanel->setText(tr("Set Panel"));
    this->addAction(setPanel);
    connect(setPanel, &QAction::triggered, [this](){
        QProcess::startDetached(QString("ukui-control-center -m ukccpanel"));
    });


    QAction * showtaskview = this->addAction(tr("Show Taskview"));
    showtaskview->setCheckable(true);
    if (m_gsettingsKeys.contains(SHOW_TASKVIEW)) {
        showtaskview->setChecked(m_gsettings->get(SHOW_TASKVIEW).toBool());
        connect(showtaskview, &QAction::triggered, [this] { showTaskView(); });
    }

    this->addAction(tr("Show Desktop"),
                      this,[=]{showDesktop();}
                    );

    this->addSeparator();

    if(QFileInfo::exists(QString("/usr/bin/ukui-system-monitor"))) {
        this->addAction(tr("Show System Monitor"),
                          this,[=] {systeMonitor();}
                        );
    }

    this->addSeparator();

    adjustPanel();

    QAction * m_lockAction  = this->addAction(tr("Lock This Panel"));
    m_lockAction->setCheckable(true);
    m_lockAction->setChecked(m_lockPanel);
    if (m_gsettingsKeys.contains(LOCK_PANEL_KEY)) {
        connect(m_lockAction, &QAction::triggered, [this] { m_gsettings->set(LOCK_PANEL_KEY,!m_gsettings->get(LOCK_PANEL_KEY).toBool());});
    }

    QAction *about;
    about = new QAction(this);
    about->setText(tr("About Kylin"));
    if (m_gsettingsKeys.contains(ABOUT_KYLIN_DISPLAY)) {
        if (m_gsettings->get(ABOUT_KYLIN_DISPLAY).toBool()) {
            this->addAction(about);
            connect(about,&QAction::triggered, [this] {
                QProcess::startDetached(QString("ukui-control-center -m About"));
            });
        }
    }
}

void ContextMenu::adjustPanel()
{
    if (m_gsettingsKeys.contains(LOCK_PANEL_KEY)) {
        m_lockPanel = m_gsettings->get(LOCK_PANEL_KEY).toBool();
    } else {
        m_lockPanel = false;
    }

    QAction *smallSizeAction;
    QAction *mediumSizeAction;
    QAction *largeSizeAction;
    QAction *customSizeAction;

    smallSizeAction = new QAction(this);
    smallSizeAction->setText(tr("Small"));
    mediumSizeAction = new QAction(this);
    mediumSizeAction->setText(tr("Medium"));
    largeSizeAction = new QAction(this);
    largeSizeAction->setText(tr("Large"));
    customSizeAction = new QAction(this);
    customSizeAction->setText(tr("Custom"));


    QMenu *panelSizeMenu;
    panelSizeMenu = new QMenu(this);
    panelSizeMenu->setTitle(tr("Adjustment Size"));
    panelSizeMenu->addAction(smallSizeAction);
    panelSizeMenu->addAction(mediumSizeAction);
    panelSizeMenu->addAction(largeSizeAction);
    panelSizeMenu->addAction(customSizeAction);
    panelSizeMenu->setWindowOpacity(0.9);
    this->addMenu(panelSizeMenu);

    smallSizeAction->setCheckable(true);
    mediumSizeAction->setCheckable(true);
    largeSizeAction->setCheckable(true);
    customSizeAction->setCheckable(true);
    if (m_gsettingsKeys.contains(PANEL_SIZE_KEY)) {
        smallSizeAction->setChecked(m_gsettings->get(PANEL_SIZE_KEY).toInt() == PANEL_SIZE_SMALL);
        mediumSizeAction->setChecked(m_gsettings->get(PANEL_SIZE_KEY).toInt() == PANEL_SIZE_MEDIUM);
        largeSizeAction->setChecked(m_gsettings->get(PANEL_SIZE_KEY).toInt() == PANEL_SIZE_LARGE);
    }
    if (m_gsettingsKeys.contains(PANEL_CUSTOM_SIZE_KEY)) {
        if (m_gsettings->get(PANEL_CUSTOM_SIZE_KEY).toInt() != 0) {
            customSizeAction->setEnabled(true);
            customSizeAction->setChecked(!smallSizeAction->isChecked() &&
                                         !mediumSizeAction->isChecked() &&
                                         !largeSizeAction->isChecked());
        } else {
            customSizeAction->setEnabled(false);
        }
    }

    connect(smallSizeAction, &QAction::triggered, [this] {
        m_gsettings->set(PANEL_SIZE_KEY, PANEL_SIZE_SMALL);
        m_gsettings->set(ICON_SIZE_KEY, ICON_SIZE_SMALL);
    });
    connect(mediumSizeAction, &QAction::triggered, [this] {
        m_gsettings->set(PANEL_SIZE_KEY, PANEL_SIZE_MEDIUM);
        m_gsettings->set(ICON_SIZE_KEY, ICON_SIZE_MEDIUM);
    });
    connect(largeSizeAction, &QAction::triggered, [this] {
        m_gsettings->set(PANEL_SIZE_KEY, PANEL_SIZE_LARGE);
        m_gsettings->set(ICON_SIZE_KEY, ICON_SIZE_LARGE);
    });
    connect(customSizeAction, &QAction::triggered, [this] {
        m_gsettings->set(PANEL_SIZE_KEY, m_gsettings->get(PANEL_CUSTOM_SIZE_KEY).toInt());
        m_gsettings->set(ICON_SIZE_KEY, m_gsettings->get(ICON_CUSTOM_SIZE_KEY).toInt());
    });

    panelSizeMenu->setDisabled(m_lockPanel);

    QAction *topPositionAction;
    QAction *bottomPositionAction;
    QAction *leftPositionAction;
    QAction *rightPositionAction;
    topPositionAction = new QAction(this);
    topPositionAction->setText(tr("Up"));
    bottomPositionAction = new QAction(this);
    bottomPositionAction->setText(tr("Bottom"));
    leftPositionAction = new QAction(this);
    leftPositionAction->setText(tr("Left"));
    rightPositionAction = new QAction(this);
    rightPositionAction->setText(tr("Right"));
    QMenu *panelPositionMenu;
    panelPositionMenu = new QMenu(this);
    panelPositionMenu->setTitle(tr("Adjustment Position"));
    panelPositionMenu->addAction(topPositionAction);
    panelPositionMenu->addAction(bottomPositionAction);
    panelPositionMenu->addAction(leftPositionAction);
    panelPositionMenu->addAction(rightPositionAction);
    this->addMenu(panelPositionMenu);

    topPositionAction->setCheckable(true);
    bottomPositionAction->setCheckable(true);
    leftPositionAction->setCheckable(true);
    rightPositionAction->setCheckable(true);
    if (m_gsettingsKeys.contains(PANEL_POSITION_KEY)) {
        topPositionAction->setChecked(m_gsettings->get(PANEL_POSITION_KEY).toInt() == 1);
        bottomPositionAction->setChecked(m_gsettings->get(PANEL_POSITION_KEY).toInt() == 0);
        leftPositionAction->setChecked(m_gsettings->get(PANEL_POSITION_KEY).toInt() == 2);
        rightPositionAction->setChecked(m_gsettings->get(PANEL_POSITION_KEY).toInt() == 3);
    }

    connect(topPositionAction, &QAction::triggered, [this] {m_gsettings->set(PANEL_POSITION_KEY, 1);});
    connect(bottomPositionAction, &QAction::triggered, [this] {m_gsettings->set(PANEL_POSITION_KEY, 0);});
    connect(leftPositionAction, &QAction::triggered, [this] {m_gsettings->set(PANEL_POSITION_KEY, 2);});
    connect(rightPositionAction, &QAction::triggered, [this] {m_gsettings->set(PANEL_POSITION_KEY, 3);});
    panelPositionMenu->setWindowOpacity(0.9);
    panelPositionMenu->setDisabled(m_lockPanel);

    QAction * hidepanel = this->addAction(tr("Hide Panel"));
    hidepanel->setDisabled(m_lockPanel);
    hidepanel->setCheckable(true);
    if (m_gsettingsKeys.contains(HIDE_PANEL_KEY)) {
        hidepanel->setChecked(m_gsettings->get(HIDE_PANEL_KEY).toBool());
        connect(hidepanel, &QAction::triggered, [this] {
            m_gsettings->set(HIDE_PANEL_KEY, !m_gsettings->get(HIDE_PANEL_KEY).toBool());
        });
    }
}

/*右键　系统监视器选项*/
void ContextMenu::systeMonitor()
{
    QProcess *process = new QProcess(this);
    process->startDetached("/usr/bin/ukui-system-monitor");
    process->deleteLater();
}

/*右键　显示桌面选项*/
void ContextMenu::showDesktop()
{
    KWindowSystem::setShowingDesktop(!KWindowSystem::showingDesktop());
}

/*右键　显示任务视图　选项*/
void ContextMenu::showTaskView()
{
    if (m_gsettingsKeys.contains(SHOW_TASKVIEW)) {
        m_gsettings->set(SHOW_TASKVIEW,!m_gsettings->get(SHOW_TASKVIEW).toBool());
    }
}
