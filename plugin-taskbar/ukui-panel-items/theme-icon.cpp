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
 * Authors: hxf <hewenfei@kylinos.cn>
 *
 */

#include "theme-icon.h"

#include <QUrl>
#include <QPainter>
#include <QFile>
#include <QImageReader>
#include <QDebug>
#include <QGuiApplication>
#include <QPalette>
#include <QImage>
#include <QtMath>
#include <QPainterPath>
#include <QGSettings>
#include "../../panel/common/common.h"

#define COLOR_DIFFERENCE 10

QColor ThemeIcon::symbolicColor = QColor(31, 32, 34, 192);

ThemeIcon::ThemeIcon(QQuickItem *parent) : QQuickPaintedItem(parent)
{
    QPalette pal = qApp->palette();
    QGSettings * styleGsettings = nullptr;
    const QByteArray styleId(ORG_UKUI_STYLE);
    if (QGSettings::isSchemaInstalled(styleId)) {
       styleGsettings = new QGSettings(styleId, QByteArray(), this);
       QString currentTheme = styleGsettings->get(STYLE_NAME).toString();
       if(currentTheme == STYLE_NAME_KEY_LIGHT){
           setForceHighLight(false);
       } else {
           setForceHighLight(true);
       }
       connect(styleGsettings, &QGSettings::changed, this, [=] (const QString &key) {
           if (key == STYLE_NAME_KEY_ICONTHEME) {
               updateRawIcon(m_source);
               update();
           }
       });
    }
}

void ThemeIcon::paint(QPainter *painter)
{
    //默认居中绘制
    QRect rect(0, 0, static_cast<int>(width()), static_cast<int>(height()));
    QPixmap target = m_rawIcon.pixmap({32, 32});

    painter->save();
    //抗锯齿,平滑过渡
    painter->setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);

    if (m_disabled) {
        QPainter p(&target);
        p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
        p.setCompositionMode(QPainter::CompositionMode_SourceIn);
        p.fillRect(target.rect(), QGuiApplication::palette().color(QPalette::Disabled, QPalette::ButtonText));

    } else if (m_highLight) {
        bool isPureColor = true;
        if(!m_forceHighlight) {
            isPureColor = isPixmapPureColor(target);
        }
        if (isPureColor) {
            QPainter p(&target);
            p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
            p.setCompositionMode(QPainter::CompositionMode_SourceIn);
            p.fillRect(target.rect(), QGuiApplication::palette().color(QPalette::HighlightedText));
        }
    } else if (m_forceHighlight) {
        if (isPixmapPureColor(target)) {
            QPainter p(&target);
            p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
            p.setCompositionMode(QPainter::CompositionMode_SourceIn);
            p.fillRect(target.rect(), QGuiApplication::palette().color(QPalette::HighlightedText));
        }
    }

    if (m_radius > 0) {
        int radius = qMin(m_radius, qMin((rect.height() / 2), (rect.width() / 2)));
        QPainterPath path;
        path.addRoundedRect(rect, radius, radius);
        painter->setClipPath(path);
    }

    painter->drawPixmap(rect, target, target.rect());
    painter->restore();
}

QVariant ThemeIcon::getSource()
{
    return m_source;
}

void ThemeIcon::setSource(const QVariant &source)
{
    if (m_source == source) {
        return;
    }
    m_source = source;
    updateRawIcon(source);
    update();
}

QString ThemeIcon::getFallBack()
{
    return m_fallback;
}

void ThemeIcon::setFallBack(const QString &fallback)
{
    if (fallback.isEmpty()) {
        qWarning() << "ThemeIcon: fallback is empty!";
        return;
    }

    if (m_rawIcon.isNull()) {
        setSource(fallback);
    }
}

void ThemeIcon::readImage(const QString &path)
{
    QFile file(path);
    if (!file.exists()) {
        qDebug() << "Error: ThemeIcon: " << QString("File not found: %1").arg(path);
        return;
    }

    if (!file.open(QFileDevice::ReadOnly)) {
        qWarning() << "Error: ThemeIcon: " << QString("Cannot open: %1").arg(path);
        return;
    }

    QImageReader imageReader(&file);
    QImage image;
    QPixmap pixmap;

    if (!imageReader.read(&image)) {
        qWarning() << "Error: ThemeIcon: " << QString("Error decoding: %1").arg(path);
        return;
    }

    pixmap = QPixmap::fromImage(image);
    m_source = path;
    file.close();
}

bool ThemeIcon::isHighLight() const
{
    return m_highLight;
}

void ThemeIcon::setHighLight(bool highLight)
{
    m_highLight = highLight;
    update();
}

bool ThemeIcon::isForceHighlight() const
{
    return m_forceHighlight;
}

void ThemeIcon::setForceHighLight(bool force)
{
    m_forceHighlight = force;
    update();
}

bool ThemeIcon::disable() const
{
    return m_disabled;
}

void ThemeIcon::setDisable(bool disable)
{
    m_disabled = disable;
    update();
}

//copy from ukui-platform-theme
bool ThemeIcon::isPixmapPureColor(const QPixmap &pixmap)
{
    if (pixmap.isNull()) {
        qWarning("pixmap is null!");
        return false;
    }
    QImage image = pixmap.toImage();

    QVector<QColor> vector;
    int total_red = 0;
    int total_green = 0;
    int total_blue = 0;
    bool pure = true;
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            if (image.pixelColor(x, y).alphaF() > 0.3) {
                QColor color = image.pixelColor(x, y);
                vector << color;
                total_red += color.red();
                total_green += color.green();
                total_blue += color.blue();
                int dr = qAbs(color.red() - symbolicColor.red());
                int dg = qAbs(color.green() - symbolicColor.green());
                int db = qAbs(color.blue() - symbolicColor.blue());
                if (dr > COLOR_DIFFERENCE || dg > COLOR_DIFFERENCE || db > COLOR_DIFFERENCE)
                    pure = false;
            }
        }
    }

    if (pure)
        return true;

    qreal squareRoot_red = 0;
    qreal squareRoot_green = 0;
    qreal squareRoot_blue = 0;
    qreal average_red = total_red / vector.count();
    qreal average_green = total_green / vector.count();
    qreal average_blue = total_blue / vector.count();
    for (QColor color : vector) {
        squareRoot_red += (color.red() - average_red) * (color.red() - average_red);
        squareRoot_green += (color.green() - average_green) * (color.green() - average_green);
        squareRoot_blue += (color.blue() - average_blue) * (color.blue() - average_blue);
    }

    qreal arithmeticSquareRoot_red = qSqrt(squareRoot_red / vector.count());
    qreal arithmeticSquareRoot_green = qSqrt(squareRoot_green / vector.count());
    qreal arithmeticSquareRoot_blue = qSqrt(squareRoot_blue / vector.count());

    return arithmeticSquareRoot_red < 2.0 && arithmeticSquareRoot_green < 2.0 && arithmeticSquareRoot_blue < 2.0;
}

void ThemeIcon::updateRawIcon(const QVariant &icon)
{
    switch (m_source.userType()) {
    case QMetaType::QPixmap:
        m_rawIcon = QIcon(m_source.value<QPixmap>());
        break;
    case QMetaType::QImage:
        m_rawIcon = QIcon(QPixmap::fromImage(m_source.value<QImage>()));
        break;
    case QMetaType::QIcon:
        m_rawIcon = m_source.value<QIcon>();
        break;
    case QMetaType::QString:
        m_rawIcon = findIcon(m_source.toString());
        break;
    default:
        break;
    }

    if (m_rawIcon.isNull()) {
        QImage image = QImage(QSize(width(), height()), QImage::Format_Alpha8);
        image.fill(Qt::transparent);
        m_rawIcon = QIcon(QPixmap::fromImage(image));
    }
}

QIcon ThemeIcon::findIcon(const QString &source)
{
    QIcon icon;
    QUrl url(source);
    QString schema = url.scheme();

    if (!schema.isEmpty()) {
        QString path = url.path();
        if (!path.isEmpty()) {
            if (schema == QLatin1String("qrc")) {
                path.prepend(QLatin1String(":"));
            }
            readImage(path);
            icon = QIcon(m_source.toString());
        } else {
            qWarning() << "Error: ThemeIcon: source is invalid! schema:" << schema;
        }
    } else {
        //qrc path: :/xxx/xxx.png
        if (source.startsWith(QLatin1String("/")) || source.startsWith(QLatin1String(":/"))) {
            readImage(source);
            icon = QIcon(m_source.toString());
        } else {
            if (!QIcon::hasThemeIcon(source)) {
                qWarning() << "Error: ThemeIcon: icon dose not exists. name:" << source;
            }
            icon = QIcon::fromTheme(source);
        }
    }
    return icon;
}

int ThemeIcon::radius()
{
    return m_radius;
}

void ThemeIcon::setRadius(int radius)
{
    m_radius = radius < 0 ? 0 : radius;
}
