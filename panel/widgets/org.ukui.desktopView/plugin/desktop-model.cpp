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
#include <gio/gio.h>

#include "desktop-model.h"
#include <QDir>
#include <QStandardPaths>
#include <XdgDesktopFile>
#include <QMetaEnum>

namespace UkuiDesktopView {
DesktopModel::DesktopModel(QObject* parent) : QAbstractListModel(parent)
{
    QString desktopFile = QStandardPaths::writableLocation(QStandardPaths::DesktopLocation);
    m_fileSystemWatcher = new UkuiSearch::FileSystemWatcher(false,
                                                            UkuiSearch::FileSystemWatcher::WatchEvents(
                                                            UkuiSearch::FileSystemWatcher::EventMove |
                                                                UkuiSearch::FileSystemWatcher::EventMoveSelf |
                                                                UkuiSearch::FileSystemWatcher::EventCreate |
                                                                UkuiSearch::FileSystemWatcher::EventDelete |
                                                                UkuiSearch::FileSystemWatcher::EventDeleteSelf |
                                                                UkuiSearch::FileSystemWatcher::EventUnmount |
                                                                UkuiSearch::FileSystemWatcher::EventModify |
                                                                UkuiSearch::FileSystemWatcher::EventAttributeChange),
                                                            UkuiSearch::FileSystemWatcher::WatchFlags(), this);
    connect(m_fileSystemWatcher, &UkuiSearch::FileSystemWatcher::created, this, &DesktopModel::onFileAdd);
    connect(m_fileSystemWatcher, &UkuiSearch::FileSystemWatcher::moveTo, this, &DesktopModel::onFileAdd);
    connect(m_fileSystemWatcher, &UkuiSearch::FileSystemWatcher::modified, this, &DesktopModel::onFileChanged);
    connect(m_fileSystemWatcher, &UkuiSearch::FileSystemWatcher::deleted, this, &DesktopModel::onFileRemove);
    connect(m_fileSystemWatcher, &UkuiSearch::FileSystemWatcher::moved, this, &DesktopModel::onFileRemove);
    connect(m_fileSystemWatcher, &UkuiSearch::FileSystemWatcher::unmounted, this, &DesktopModel::onFileRemove);
    connect(m_fileSystemWatcher, &UkuiSearch::FileSystemWatcher::accessibleChanged, this, &DesktopModel::onFileChanged);
    m_fileSystemWatcher->addWatch(desktopFile);
    QDir dir(desktopFile);
    for(const auto& file : dir.entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot)) {
        onFileAdd(file.absolutePath());
    }

}

QHash<int, QByteArray> DesktopModel::roleNames() const
{
    QHash<int, QByteArray> roles = QAbstractItemModel::roleNames();
    const QMetaEnum e = metaObject()->enumerator(metaObject()->indexOfEnumerator("DesktopItemRoles"));

    for (int i = 0; i < e.keyCount(); ++i) {
        roles.insert(e.value(i), e.key(i));
    }
    return roles;
}

QVariant DesktopModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= m_items.count()) {
        return {};
    }
    auto item = m_items.at(index.row());
    if(!item) {
        return {};
    }
    switch (role) {
        case Path:
            return item->path();
        case Id:
            return item->id();
        case Name:
            return item->name();
        case Icon:
            return item->icon();
        case Type:
            return item->type();
        case Row:
            return item->row();
        case Column:
            return item->column();
        case RowSpan:
            return item->rowSpan();
        case ColumnSpan:
            return item->columnSpan();
        case TopLeftCornerMark:
            return item->topLeftCornerMark();
        case TopRightCornerMark:
            return item->topRightCornerMark();
        case BottomLeftCornerMark:
            return item->bottomLeftCornerMark();
        case BottomRightCornerMark:
            return item->bottomRightCornerMark();
        case ScreenId:
            return item->screenId();
        default:
            return {};
    }
}

QModelIndex DesktopModel::index(int row, int column, const QModelIndex& parent) const
{
    return QAbstractListModel::index(row, column, parent);
}

int DesktopModel::rowCount(const QModelIndex& parent) const
{
    return m_items.count();
}

bool DesktopModel::setData(const QModelIndex& index, const QVariant& value, int role)
{
    if (!index.isValid() || index.row() >= m_items.count()) {
        return {};
    }
    auto item = m_items.at(index.row());
    if(!item) {
        return {};
    }
    switch (role) {
        case Name:
            item->setName(value.toString());
            Q_EMIT dataChanged(index, index, {Name});
            break;
        case Row:
            item->setRow(value.toInt());
            Q_EMIT dataChanged(index, index, {Row});
            break;
        case Column:
            item->setColumn(value.toInt());
            Q_EMIT dataChanged(index, index, {Column});
            break;
        case RowSpan:
            item->setRowSpan(value.toInt());
            Q_EMIT dataChanged(index, index, {RowSpan});
            break;
        case ColumnSpan:
            item->setColumnSpan(value.toInt());
            Q_EMIT dataChanged(index, index, {ColumnSpan});
            break;
        case ScreenId:
            item->setScreenId(value.toInt());
            Q_EMIT dataChanged(index, index, {ScreenId});
            break;
        default: ;
    }
    return true;
}

UkuiQuick::WidgetContainer* DesktopModel::container() const
{
    return m_container;
}

void DesktopModel::setContainer(UkuiQuick::WidgetContainer* container)
{
    if(m_container != container) {
        m_container = container;
        if(container) {
            QList<int> oldWidgets;
            for(int i = 0; i < m_items.size(); ++i) {
                if(m_items[i]->type() == DesktopItem::Widget) {
                    oldWidgets << i;
                }
            }
            for (int index : oldWidgets) {
                beginRemoveRows(QModelIndex(), index, index);
                delete m_items.takeAt(index);
                endRemoveRows();
            }

            for(auto w : container->widgets()) {
                beginInsertRows(QModelIndex(), m_items.size(), m_items.size());
                auto item = new DesktopItem();
                item->setType(DesktopItem::Widget);
                item->setId(w->id());
                item->setInstanceId(w->instanceId());
                m_items.append(item);
                endInsertRows();
            }
        }
        Q_EMIT containerChanged();
    }
}

void DesktopModel::addWidget(const QString& id)
{
    if(!m_container) {
        return;
    }
    auto config = m_container->config();

}

void DesktopModel::onFileAdd(const QString &path)
{
    auto item = new DesktopItem();
    item->setPath(path);
    initFileItem(item, path);
    beginInsertRows(QModelIndex(), m_items.size(), m_items.size());
    m_items.append(item);
    endInsertRows();
}

void DesktopModel::onFileRemove(const QString &path)
{
    for(int i = 0; i < m_items.size(); ++i) {
        if(m_items[i]->path() == path) {
            beginRemoveRows(QModelIndex(), i, i);
            delete m_items.takeAt(i);
            endRemoveRows();
            break;
        }
    }
}

void DesktopModel::onFileChanged(const QString &path)
{
    for (int i = 0; i < m_items.size(); ++i) {
        auto item = m_items[i];
        if(item->path() == path) {
            initFileItem(item, path);
            Q_EMIT dataChanged(index(i, 0, {})
                               , index(i, 0, {})
                               , QVector<int>() << Type << Name << Icon << TopLeftCornerMark << BottomLeftCornerMark);
            break;
        }
    }
}

void DesktopModel::initFileItem(DesktopItem* item, const QString& path)
{
    if(path.endsWith(".desktop")) {
        XdgDesktopFile desktopFile{};
        desktopFile.load(path);
        if(desktopFile.isValid()) {
            item->setType(DesktopItem::Application);
            item->setName(desktopFile.localizedValue("Name").toString());
            QString iconName = desktopFile.iconName();
            if(iconName.startsWith("/")) {
                if(QFile::exists(iconName)) {
                    item->setIcon(QIcon(iconName));
                }
            } else {
                item->setIcon(QIcon::fromTheme(iconName));
            }
            return;
        }
    }

    item->setType(DesktopItem::File);
    item->setName(QFileInfo(path).fileName());
    item->setIcon(getFileIcon(path));

    QFileInfo info(path);
    if(!info.isReadable() || (info.isSymLink() && !info.exists())) {
        item->setTopLeftCornerMark(QIcon::fromTheme("emblem-unreadable"));
    } else if(!info.isWritable()) {
        item->setTopLeftCornerMark(QIcon::fromTheme("emblem-readonly"));
    }
    if(info.isSymLink()) {
        item->setBottomLeftCornerMark(QIcon::fromTheme("emblem-link-symbolic"));
    }
}

QIcon DesktopModel::getFileIcon(const QString& uri)
{
    GFile *file = g_file_new_for_uri(uri.toUtf8().constData());
    GFileInfo *info = g_file_query_info(file,
                      G_FILE_ATTRIBUTE_STANDARD_ICON,
                      G_FILE_QUERY_INFO_NONE,
                      nullptr,
                      nullptr);
    if(!G_IS_FILE_INFO(info)) {
        g_object_unref(file);
        g_object_unref(info);
        return loadIcon("unknown",QIcon(":/res/icons/unknown.svg"));
    }
    GIcon *g_icon = g_file_info_get_icon(info);
    if(G_IS_ICON(g_icon)) {
        const gchar* const* icon_names = g_themed_icon_get_names(G_THEMED_ICON(g_icon));
        if(icon_names) {
            auto p = icon_names;
            while(*p) {
                QIcon icon = loadIcon(*p);
                if(!icon.isNull()) {
                    g_object_unref(file);
                    g_object_unref(info);
                    return icon;
                }
                p++;
            }
        }
    }
    g_object_unref(file);
    g_object_unref(info);
    return loadIcon("unknown",QIcon(":/res/icons/unknown.svg"));
}

QIcon DesktopModel::loadIcon(const QString& name, const QIcon& fallback)
{
    if(QFile::exists(name)) {
        QIcon icon(name);
        if(!QIcon(name).isNull()) {
            return icon;
        }
        return fallback;
    }
    return QIcon::fromTheme(name,fallback);
}
}