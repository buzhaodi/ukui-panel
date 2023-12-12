#ifndef UKUI_PANEL_START_MENU_BUTTON_H
#define UKUI_PANEL_START_MENU_BUTTON_H

#include <QObject>

class SearchButton : public QObject
{
    Q_OBJECT
public:
    explicit SearchButton(QObject *parent=nullptr);

    Q_INVOKABLE void openUkuiSearch();
    Q_INVOKABLE void openSearchSetting();
};

#endif //UKUI_PANEL_START_MENU_BUTTON_H
