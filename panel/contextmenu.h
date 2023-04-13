#ifndef CONTEXTMENU_H
#define CONTEXTMENU_H

#include <QObject>
#include <QMenu>
#include <QGSettings>
#include "common/common.h"

class ContextMenu : public QMenu
{
    Q_OBJECT
public:
    explicit ContextMenu(QWidget *parent = nullptr);

private:
    void adjustPanel();

    QGSettings *m_gsettings;
    QStringList m_gsettingsKeys;
    bool m_lockPanel;

//signals:
private Q_SLOTS:
    void systeMonitor();
    void showDesktop();
    void showTaskView();
};

#endif // CONTEXTMENU_H
