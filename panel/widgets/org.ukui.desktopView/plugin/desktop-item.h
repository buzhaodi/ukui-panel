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
#ifndef DESKTOP_ITEM_H
#define DESKTOP_ITEM_H

#include <QObject>
#include <QIcon>
namespace UkuiDesktopView {
class DesktopItem : public QObject
{
    Q_OBJECT
public:
    enum Type
    {
        File,
        Application,
        Widget,
        Computer,
        TrashCan,
        Home
    };
    Q_ENUM(Type)
    explicit DesktopItem(QObject *parent = nullptr);
    Type type() const;
    void setType(Type type);

    QString path() const;
    void setPath(const QString &path);

    QString id() const;
    void setId(const QString &id);

    QString instanceId() const;
    void setInstanceId(int id);

    QIcon icon();
    void setIcon(const QIcon &icon);

    QString name() const;
    void setName(const QString&name);

    int row() const;
    void setRow(uint row);

    int column() const;
    void setColumn(uint column);

    int rowSpan() const;
    void setRowSpan(uint rowSpan);

    int columnSpan() const;
    void setColumnSpan(uint columnSpan);

    QIcon topLeftCornerMark() const;
    void setTopLeftCornerMark(const QIcon &icon);

    QIcon topRightCornerMark() const;
    void setTopRightCornerMark(const QIcon &icon);

    QIcon bottomLeftCornerMark() const;
    void setBottomLeftCornerMark(const QIcon &icon);

    QIcon bottomRightCornerMark() const;
    void setBottomRightCornerMark(const QIcon &icon);

    int screenId() const;
    void setScreenId(int screenId);

private:
    Type m_type = File;
    QString m_id;
    QIcon m_icon;
    QString m_name;
    int m_row;
    int m_column;
    int m_rowSpan;
    int m_columnSpan;
};
}


#endif //DESKTOP_ITEM_H
