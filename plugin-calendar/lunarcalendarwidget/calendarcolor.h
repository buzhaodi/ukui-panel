#ifndef CALENDARCOLOR_H
#define CALENDARCOLOR_H

#include <QColor>

namespace  CalendarColor {
    enum Color{
        TEXT = 1, //Text
        BACKGROUND = 2, //Background
        CLICKED =3, //Highlight
        CLICKED_TEXT = 4, //HighlightText
        OTHER_TEXT = 5, //Shadow
        HOLIDAY = 6, //Red
        WORK = 7 //Orange
    };


class CalendarColor
{
public:
    CalendarColor();
public:
    static QColor getThemeColor(Color c);
};

}
#endif // CALENDARCOLOR_H
