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
#ifndef DESKTOP_MODEL_H
#define DESKTOP_MODEL_H

#include <QAbstractListModel>
#include <widget-container.h>
#include <FileSystemWatcher>
#include "desktop-item.h"

namespace UkuiDesktopView {

class DesktopItem;
class DesktopModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(UkuiQuick::WidgetContainer *container READ container WRITE setContainer NOTIFY containerChanged REQUIRED)
public:
    enum DesktopItemRoles {
        Path= Qt::UserRole + 1, //文件Url,
        Id,                    //Widget Id
        InstanceId,            //Widget 的instanceId
        Name,                  //名称
        Icon,                  //图标
        Type,                  //类型
        Row,                   //起始位置所在行
        Column,                //起始位置所在列
        RowSpan,               //行跨度
        ColumnSpan,             //列跨度
        TopLeftCornerMark,      //左上角标记
        TopRightCornerMark,     //右上角标记
        BottomLeftCornerMark,   //左下角标记
        BottomRightCornerMark, //右下角标记
        ScreenId                //屏幕Id
    };
    Q_ENUM(DesktopItemRoles)
    explicit DesktopModel(QObject *parent = nullptr);

    QHash<int, QByteArray> roleNames() const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QModelIndex index(int row, int column, const QModelIndex &parent) const override;
    int rowCount(const QModelIndex &parent) const override;
    bool setData(const QModelIndex& index, const QVariant& value, int role) override;

    UkuiQuick::WidgetContainer *container() const;
    void setContainer(UkuiQuick::WidgetContainer *container);

    void addWidget(const QString &id);

Q_SIGNALS:
    void containerChanged();

private Q_SLOTS:
    void onFileAdd(const QString &path);
    void onFileRemove(const QString &path);
    void onFileChanged(const QString &path);

private:
    void initFileItem(DesktopItem *item, const QString &path);
    static QIcon getFileIcon(const QString &uri);
    static QIcon loadIcon(const QString &name, const QIcon &fallback = {});
    UkuiQuick::WidgetContainer *m_container = nullptr;
    QVector<DesktopItem *> m_items;
    UkuiSearch::FileSystemWatcher *m_fileSystemWatcher = nullptr;
};
}


#endif //DESKTOP_MODEL_H
