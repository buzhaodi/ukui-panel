#ifndef UKUI_PANEL_START_MENU_BUTTON_H
#define UKUI_PANEL_START_MENU_BUTTON_H

#include <QObject>

class QAction;

class StartMenuButton : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QList<QAction *> userActions MEMBER m_userActions CONSTANT)
    Q_PROPERTY(QList<QAction *> powerActions MEMBER m_powerActions CONSTANT)
public:
    explicit StartMenuButton(QObject *parent=nullptr);

    Q_INVOKABLE void openStartMenu();

public Q_SLOTS:
    void execSessionAction(const QString &action);

    // TODO: Reload Config
    // void reloadActions();

private:
    void loadUserAction();
    void loadPowerAction();

private:
    QList<QAction *> m_userActions;
    QList<QAction *> m_powerActions;
};

#endif //UKUI_PANEL_START_MENU_BUTTON_H
