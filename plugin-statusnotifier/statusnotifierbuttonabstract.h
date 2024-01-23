/*
 * Copyright (C) 2022, KylinSoft Co., Ltd.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 *
 * Authors: Nicole <buxiaoqing@kylinos.cn>
 *
 */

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
