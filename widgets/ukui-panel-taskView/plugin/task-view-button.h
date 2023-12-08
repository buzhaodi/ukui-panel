#ifndef UKUI_PANEL_START_MENU_BUTTON_H
#define UKUI_PANEL_START_MENU_BUTTON_H

#include <QObject>

class TaskViewButton : public QObject
{
    Q_OBJECT
public:
    explicit TaskViewButton(QObject *parent=nullptr);

    Q_INVOKABLE void showTaskView();
};

#endif //UKUI_PANEL_START_MENU_BUTTON_H
