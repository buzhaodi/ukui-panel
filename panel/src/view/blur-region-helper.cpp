/*
 * Copyright (C) 2024, KylinSoft Co., Ltd.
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
 */

#include "blur-region-helper.h"
#include <QPainterPath>

namespace UkuiPanel {
BlurRegionHelper::BlurRegionHelper(QObject *parent) : QObject(parent)
{
}

BlurRegionHelper::~BlurRegionHelper()
{
}

void BlurRegionHelper::addItem(QQuickItem *item, int radius )
{
    if(!item || (m_items.contains(item) && m_items.value(item) == radius)) {
        return;
    }
    m_items.insert(item, radius);
    connect(item, &QQuickItem::xChanged, this, [&, item](){
        onItemChanged(item);
    });
    connect(item, &QQuickItem::yChanged, this, [&, item](){
        onItemChanged(item);
    });
    connect(item, &QQuickItem::widthChanged, this, [&, item](){
        onItemChanged(item);
    });
    connect(item, &QQuickItem::heightChanged, this, [&, item](){
        onItemChanged(item);
    });
    connect(item, &QQuickItem::destroyed, this, [&, item](){
        removeItem(item);
    });
}

void BlurRegionHelper::removeItem(QQuickItem *item)
{
    if(!item) {
        return;
    }
    m_items.remove(item);
    m_region.remove(item);
    onItemChanged(nullptr);
}

void BlurRegionHelper::onItemChanged(QQuickItem *item)
{
    if(item) {
        QPainterPath path;
        path.addRoundedRect(item->mapToScene(QPointF(0, 0)).x(),  item->mapToScene(QPointF(0, 0)).y(), item->width(), item->height(), m_items.value(item), m_items.value(item));
        m_region.insert(item, path.toFillPolygon().toPolygon());
    }
    QRegion region;
    for(const QRegion &r : m_region) {
        region += r;
    }
    Q_EMIT regionUpdated(region);
}

QRegion BlurRegionHelper::region()
{
    QRegion region;
    for(const QRegion &r : m_region) {
        region += r;
    }
    return region;
}
} // UkuiPanel