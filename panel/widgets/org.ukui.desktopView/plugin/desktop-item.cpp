/*
* Copyright (C) 2025, KylinSoft Co., Ltd.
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
 * Authors: iaom <zhangpengfei@kylinos.cn>
 *
 */

#include "desktop-item.h"
namespace UkuiDesktopView {
DesktopItem::DesktopItem(QObject* parent) : QObject(parent), m_row(-1), m_column(-1), m_rowSpan(-1), m_columnSpan(-1)
{
}

DesktopItem::Type DesktopItem::type() const
{
}

void DesktopItem::setType(Type type)
{
}

QString DesktopItem::path() const
{
}

void DesktopItem::setPath(const QString& url)
{
}

QString DesktopItem::id() const
{
}

void DesktopItem::setId(const QString& id)
{
}

QString DesktopItem::instanceId() const
{
}

void DesktopItem::setInstanceId(int id)
{
}

QIcon DesktopItem::icon()
{
}

void DesktopItem::setIcon(const QIcon& icon)
{
}

QString DesktopItem::name() const
{
}

void DesktopItem::setName(const QString& name)
{
}

int DesktopItem::row() const
{
}

void DesktopItem::setRow(uint row)
{
}

int DesktopItem::column() const
{
}

void DesktopItem::setColumn(uint column)
{
}

int DesktopItem::rowSpan() const
{
}

void DesktopItem::setRowSpan(uint rowSpan)
{
}

int DesktopItem::columnSpan() const
{
}

void DesktopItem::setColumnSpan(uint columnSpan)
{
}

QIcon DesktopItem::topLeftCornerMark() const
{
}

void DesktopItem::setTopLeftCornerMark(const QIcon& icon)
{
}

QIcon DesktopItem::topRightCornerMark() const
{
}

void DesktopItem::setTopRightCornerMark(const QIcon& icon)
{
}

QIcon DesktopItem::bottomLeftCornerMark() const
{
}

void DesktopItem::setBottomLeftCornerMark(const QIcon& icon)
{
}

QIcon DesktopItem::bottomRightCornerMark() const
{
}

void DesktopItem::setBottomRightCornerMark(const QIcon& icon)
{
}
}
