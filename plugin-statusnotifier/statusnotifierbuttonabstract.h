#ifndef STATUSNOTIFIERBUTTONABSTRACT_H
#define STATUSNOTIFIERBUTTONABSTRACT_H
#include <QToolButton>
#include <QGSettings>
#include <QEvent>
#include <QMouseEvent>
#include "../panel/iukuipanelplugin.h"

class StatusNotifierButtonAbstract : public QToolButton
{
    Q_OBJECT
public:
    StatusNotifierButtonAbstract(QWidget *parent = 0);
    virtual QString getTypeName() = 0;
};

#endif // STATUSNOTIFIERBUTTONABSTRACT_H
