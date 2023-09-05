#ifndef UKUI_PANEL_START_MENU_BUTTON_H
#define UKUI_PANEL_START_MENU_BUTTON_H

#include <QObject>

class StartMenuButton : public QObject
{
    Q_OBJECT
public:
    explicit StartMenuButton(QObject *parent=nullptr);

    Q_INVOKABLE void openStartMenu();
};

#endif //UKUI_PANEL_START_MENU_BUTTON_H
