/*
 *
 *  * Copyright (C) 2023, KylinSoft Co., Ltd.
 *  *
 *  * This program is free software: you can redistribute it and/or modify
 *  * it under the terms of the GNU General Public License as published by
 *  * the Free Software Foundation, either version 3 of the License, or
 *  * (at your option) any later version.
 *  *
 *  * This program is distributed in the hope that it will be useful,
 *  * but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  * GNU General Public License for more details.
 *  *
 *  * You should have received a copy of the GNU General Public License
 *  * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 *  *
 *  * Authors: iaom <zhangpengfei@kylinos.cn>
 *
 */

#include "ukui-task-manager.h"
#include <QVector>
#include <QSettings>
#include <QHash>
#include <QVariant>
#include <QDir>
#include <QFile>
#include <QDBusMessage>
#include <QDBusConnection>
#include <QTranslator>
#include <QScreen>

#include <KWindowSystem>
#include <qglobal.h>
#include "task-manager-item.h"
#include "taskmanageradaptor.h"
#include "utils.h"
#include <config-loader.h>
#include "window-manager.h"

static const QString SETTINGS_FILE(QDir::homePath() + "/.config/org.ukui/ukui-task-manager/ukui-task-manager.conf");
static const QString QUICK_LAUNCHER("quickLauncher");

static const QString HIGHLIGHT_WINDOW_SERVICE = QStringLiteral("org.kde.KWin.HighlightWindow");
static const QString HIGHLIGHT_WINDOW_PATH = QStringLiteral("/org/kde/KWin/HighlightWindow");
static const QString &HIGHLIGHT_WINDOW_INTERFACE = HIGHLIGHT_WINDOW_SERVICE;
static const QString NOTIFICATION_SERVICE = QStringLiteral("org.freedesktop.Notifications");
static const QString NOTIFICATION_PATH = QStringLiteral("/org/freedesktop/Notifications");
static const QString NOTIFICATION_INTERFACE = QStringLiteral("org.ukui.NotificationServer");
static const QStringList DEFAULT_QUICK_LAUNCHERS = {"/usr/share/applications/peony.desktop",
                                                    "/usr/share/applications/firefox.desktop",
                                                    "/usr/share/applications/kylin-software-center.desktop",
                                                    "/usr/share/applications/kylin-screenshot.desktop",
                                                    "/usr/share/applications/ukui-control-center.desktop",
                                                    };
namespace TaskManager
{

class Q_DECL_HIDDEN UkuiTaskManager::Private
{
public:
    explicit Private(UkuiTaskManager *q = nullptr);
    ~Private();

    void windowAdded(const QString &windowId);
    void windowRemoved(const QString &windowId);
    void skipTaskbarChanged(const QString& windowId);
    void activeWindowChanged(const QString& windowId);
    void loadSettings();
    void save() const;
    void loadWindows();
    void newItem(const QString &wid);
    void onNotificationServiceChanged(const QString &service, const QString &oldOwner, const QString &newOwner);
    void connectToNotificationServer();

    QVector<TaskManagerItem *> m_items;

    QSettings *m_settings = nullptr;
    QHash<QString, int> m_quickLauncherItemsIndex;

    uint m_groupID = 0; //当窗口的group为空时使用
    QTranslator *m_translator = nullptr;
    QDBusServiceWatcher *m_watcher = nullptr;
    bool m_connectedToNotificationServer = false;
    QString m_activeWindow;
    TaskManager::Actions m_windowActions;

private:
    UkuiTaskManager *q = nullptr;
};

UkuiTaskManager::Private::Private(UkuiTaskManager *q) : q(q)
{
}

UkuiTaskManager::Private::~Private()
{
    qDeleteAll(m_items);
    qDeleteAll(m_windowActions);
}

void UkuiTaskManager::Private::loadSettings()
{
    //TODO：兼容老版本配置文件
    if (!m_settings) {
        m_settings = UkuiQuick::ConfigLoader::getGlobalWidgetConfig("org.ukui.panel.taskManager")->settings();
    }
    if(!m_settings->childGroups().contains(QUICK_LAUNCHER)) {
        m_settings->beginGroup(QUICK_LAUNCHER);
        for(const QString &desktop : DEFAULT_QUICK_LAUNCHERS) {
            if(QFile::exists(desktop)) {
                m_settings->setValue(QString::number(m_settings->allKeys().size()), desktop);
            }
        }
        m_settings->endGroup();
        m_settings->sync();
    }
    m_settings->beginGroup(QUICK_LAUNCHER);
    for (const QString &index: m_settings->allKeys()) {
        QString desktopFile = m_settings->value(index).toString();
        if (QFile::exists(desktopFile)) {
            auto item = new TaskManagerItem(desktopFile);
            connect(item, &TaskManagerItem::dataUpdated, q, [&, item](const QVector<int> &roles){
                QModelIndex changeIndex = q->index(m_items.indexOf(item), 0, QModelIndex());
                q->dataChanged(changeIndex, changeIndex, roles);
            });
            connect(q, &UkuiTaskManager::unReadMessagesNumberUpdate, item, &TaskManagerItem::updateUnreadMessagesNum);
            item->setQuickLauncherIndex(index.toInt());
            item->init();
            q->beginInsertRows(QModelIndex(), m_items.size(), m_items.size());
            m_items.append(item);
            m_quickLauncherItemsIndex.insert(desktopFile, m_items.size() - 1);
            q->endInsertRows();
        } else {
            m_settings->remove(index);
        }
    }
    m_settings->endGroup();
}

void UkuiTaskManager::Private::windowAdded(const QString &windowId)
{
    //过滤不需要显示的窗口
    if(WindowManager::skipTaskBar(windowId)) {
        return;
    }
    QString windowGroup = WindowManager::windowGroup(windowId);
    if (windowGroup.isEmpty()) {
        windowGroup = QString::number(++m_groupID);
    }
    for (auto item : m_items) {
        //避免重复添加
        if(item->winIDs().contains(windowId)) {
            return;
        }
        //组已经存在，增加一个窗口
        if (item->group() == windowGroup) {
            item->addWinID(windowId);
            return;
        }
    }
    newItem(windowId);
}

void UkuiTaskManager::Private::windowRemoved(const QString &windowId)
{
    for (int index = 0; index < m_items.size(); ++index) {
        auto item = m_items.at(index);
        if (item->winIDs().contains(windowId)) {
            item->removeWinID(windowId);
            if (item->winIDs().isEmpty() && !item->hasLauncher()) {
                q->beginRemoveRows(QModelIndex(), index, index);
                delete m_items.takeAt(index);
                q->endRemoveRows();
            }
            break;
        }
    }
}

void UkuiTaskManager::Private::skipTaskbarChanged(const QString &windowId)
{
    bool skipTaskBar = WindowManager::skipTaskBar(windowId);
    QString windowGroup = WindowManager::windowGroup(windowId);
    bool handled = false;
    for (int index = 0; index < m_items.size(); ++index) {
        auto item = m_items.at(index);
        if (item->winIDs().contains(windowId)) {
            if(skipTaskBar) {
                item->removeWinID(windowId);
                if (item->winIDs().isEmpty() && !item->hasLauncher()) {
                    q->beginRemoveRows(QModelIndex(), index, index);
                    delete m_items.takeAt(index);
                    q->endRemoveRows();
                }
            }
            handled = true;
            break;
        } else if(item->group() == windowGroup && !windowGroup.isEmpty() && !skipTaskBar) {
            item->addWinID(windowId);
            handled = true;
            break;
        }
    }
    if(!handled) {
        if(!skipTaskBar) {
            newItem(windowId);
        }
    }
}

void UkuiTaskManager::Private::activeWindowChanged(const QString &windowId)
{
    if(windowId == m_activeWindow) {
        return;
    }
    for(auto item : m_items) {
        if(item->currentDesktopWinIDs().contains(m_activeWindow)) {
            item->setHasActiveWindow(false);
        }
        if(item->currentDesktopWinIDs().contains(windowId)) {
            item->setHasActiveWindow(true);
        }
    }
    m_activeWindow = windowId;
}

void UkuiTaskManager::Private::loadWindows()
{
    for (const QString &winID: WindowManager::windows()) {
        windowAdded(winID);
    }
}

void UkuiTaskManager::Private::newItem(const QString &wid)
{
    //获取desktop文件全路径
    QString desktopFile = Utils::desktopFileFromWid(wid);
    //查看是否存在快速启动按钮
    int quickLauncherItemIndex = m_quickLauncherItemsIndex.value(desktopFile, -1);
    if (quickLauncherItemIndex >= 0) {
        m_items.at(quickLauncherItemIndex)->addWinID(wid);
        return;
    }

    //新增一个item
    auto newItem = new TaskManagerItem(QStringList{wid});
    newItem->setID(desktopFile);
    newItem->init();
    connect(q, &UkuiTaskManager::unReadMessagesNumberUpdate, newItem, &TaskManagerItem::updateUnreadMessagesNum);

    QObject::connect(newItem, &TaskManagerItem::dataUpdated, q, [&, newItem](const QVector<int> &roles){
        QModelIndex changeIndex = q->index(m_items.indexOf(newItem), 0, QModelIndex());
        q->dataChanged(changeIndex, changeIndex, roles);
    });
    q->beginInsertRows(QModelIndex(), m_items.size(), m_items.size());
    m_items.append(newItem);
    q->endInsertRows();
}

void UkuiTaskManager::Private::save() const
{
    m_settings->beginGroup(QUICK_LAUNCHER);
    m_settings->remove("");
    for(const QString & desktopFile : m_quickLauncherItemsIndex.keys()) {
        m_settings->setValue(QString::number(m_items.at(m_quickLauncherItemsIndex.value(desktopFile))->quickLauncherIndex()), desktopFile);
    }
    m_settings->endGroup();
    m_settings->sync();
}

void UkuiTaskManager::Private::onNotificationServiceChanged(const QString &service, const QString &oldOwner,
                                                            const QString &newOwner)
{
    if(!oldOwner.isEmpty()) {
        QDBusConnection::sessionBus().disconnect(NOTIFICATION_SERVICE,
                                                 NOTIFICATION_PATH,
                                                 NOTIFICATION_INTERFACE,
                                                 QStringLiteral("UnreadMessagesNumberUpdated"),
                                                 q,
                                                 SLOT(unReadMessagesNumberUpdate));
        m_connectedToNotificationServer = false;
        if(!newOwner.isEmpty()) {
            connectToNotificationServer();
        }
    } else if(!newOwner.isEmpty()) {
        if(!m_connectedToNotificationServer) {
            return;
        }
        connectToNotificationServer();
    }
}

void UkuiTaskManager::Private::connectToNotificationServer()
{
    m_connectedToNotificationServer = QDBusConnection::sessionBus().connect(NOTIFICATION_SERVICE,
                                                                            NOTIFICATION_PATH,
                                                                            NOTIFICATION_INTERFACE,
                                                                            QStringLiteral("UnreadMessagesNumberUpdated"),
                                                                            q,
                                                                            SLOT(unReadMessagesNumberUpdate));
}

UkuiTaskManager::UkuiTaskManager(QObject *parent) : QAbstractListModel(parent), d(new Private(this))
{
    d->m_translator = new QTranslator(this);
    if (!d->m_translator->load(QString(TRANSLATION_FILE_DIR) + "/libukui-task-manager_" + QLocale::system().name() + ".qm")) {
        qWarning() << "Load translations file" << QLocale::system().name() << "failed!";;
    }
    qApp->installTranslator(d->m_translator);
    new TaskManagerAdaptor(this);
    //加载配置文件，初始化快速启动按钮
    d->loadSettings();
    //加载当前打开的窗口
    d->loadWindows();
    connect(WindowManager::self(), &WindowManager::windowAdded, this, [&](const QString &winId) {
        d->windowAdded(winId);
    });
    connect(WindowManager::self(), &WindowManager::windowRemoved, this, [&](const QString &winId) {
        d->windowRemoved(winId);
    });
    connect(WindowManager::self(), &WindowManager::skipTaskbarChanged, this, [&](const QString &winId) {
        d->skipTaskbarChanged(winId);
    });
    connect(WindowManager::self(), &WindowManager::windowStateChanged, this, [&](const QString &winId) {
        d->skipTaskbarChanged(winId);
    });
    connect(WindowManager::self(), &WindowManager::activeWindowChanged, this, [&](const QString &winId){
        d->activeWindowChanged(winId);
    });
    d->m_activeWindow = WindowManager::currentActiveWindow();

    auto conn = QDBusConnection::sessionBus();
    d->m_watcher = new QDBusServiceWatcher(QStringLiteral("org.freedesktop.Notifications"),
                                           conn,
                                           QDBusServiceWatcher::WatchForOwnerChange,
                                           this);
    connect(d->m_watcher, &QDBusServiceWatcher::serviceOwnerChanged,this,[&](const QString &service, const QString &oldOwner, const QString &newOwner){
        d->onNotificationServiceChanged(service, oldOwner, newOwner);
            });
    d->connectToNotificationServer();
}

UkuiTaskManager::~UkuiTaskManager()
{
    if (d) {
        delete d;
        d = nullptr;
    }
}

QHash<int, QByteArray> UkuiTaskManager::roleNames() const
{
    QHash<int, QByteArray> roles = QAbstractItemModel::roleNames();
    QMetaEnum e = metaObject()->enumerator(metaObject()->indexOfEnumerator("AdditionalRoles"));

    for (int i = 0; i < e.keyCount(); ++i) {
        roles.insert(e.value(i), e.key(i));
    }
    return roles;
}

QVariant UkuiTaskManager::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= d->m_items.count()) {
        return {};
    }
    TaskManagerItem *item = d->m_items.at(index.row());

    if (!item) {
        return {};
    }
    switch (role) {
        case Qt::DisplayRole:
            return item->name();
        case Icon:
            return item->icon();
        case Id:
            return item->ID();
        case Name:
            return item->name();
        case GenericName:
            return item->genericName();
        case WinIdList:
            return item->winIDs();
        case CurrentDesktopWinIdList:
            return item->currentDesktopWinIDs();
        case WinIdsOnScreens:
            return QVariant::fromValue(item->winIdOnScreens());
        case WindowTitles:
            return QVariant::fromValue(item->windowTitles());
        case WindowIcons:
            return QVariant::fromValue(item->windowIcons());
        case DemandsAttentionWinIdList:
            return item->demandsAttentionWinIDs();
        case ApplicationMenuServiceName:
        case ApplicationMenuObjectPath:
            return QString();
        case QuickLauncherIndex:
            return item->quickLauncherIndex();
        case Actions:
            return QVariant::fromValue(item->actions());
        case UnreadMessagesNum:
            return item->unReadMessagesNum();
        case HasActiveWindow:
            return item->hasActiveWindow();
        default:
            return {};
    }
    Q_UNREACHABLE();
}

QModelIndex UkuiTaskManager::index(int row, int column, const QModelIndex &parent) const
{
    if (row < 0 || column != 0) {
        return {};
    }
    return createIndex(row, column, nullptr);
}

int UkuiTaskManager::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : d->m_items.count();
}

bool UkuiTaskManager::addToTaskbar(const QString &desktopFile)
{
    if (!QFile::exists(desktopFile) || d->m_quickLauncherItemsIndex.contains(desktopFile)) {
        return false;
    }
    AddQuickLauncher(desktopFile, d->m_quickLauncherItemsIndex.size());
    return true;
}

void UkuiTaskManager::AddQuickLauncher(const QString &desktopFile, int order)
{
    //改位置或取消固定
    if(d->m_quickLauncherItemsIndex.keys().contains(desktopFile)) {
        int modelIndex = d->m_quickLauncherItemsIndex.value(desktopFile);
        auto targetItem = d->m_items.at(modelIndex);
        int oldOrder = targetItem->quickLauncherIndex();
        if (oldOrder == order) {
            return;
        }
        if (order < 0) {
            targetItem->setQuickLauncherIndex(-1);
            d->m_quickLauncherItemsIndex.remove(desktopFile);
            if (targetItem->winIDs().isEmpty()) {
                beginRemoveRows(QModelIndex(), modelIndex, modelIndex);
                delete d->m_items.takeAt(modelIndex);
                endRemoveRows();
            }
        } else if (oldOrder >= 0) {
            if (order > oldOrder) {
                if (order > d->m_quickLauncherItemsIndex.size() - 1) {
                    order = d->m_quickLauncherItemsIndex.size() - 1;
                }
                targetItem->setQuickLauncherIndex(order);
                QHashIterator<QString, int> iter(d->m_quickLauncherItemsIndex);
                while (iter.hasNext()) {
                    iter.next();
                    auto item = d->m_items.at(iter.value());
                    if (iter.key() != desktopFile && item->quickLauncherIndex() > oldOrder &&
                        item->quickLauncherIndex() <= order && item->hasLauncher()) {
                        item->setQuickLauncherIndex(item->quickLauncherIndex() - 1);
                    }
                }
            } else {
                targetItem->setQuickLauncherIndex(order);
                QHashIterator<QString, int> iter(d->m_quickLauncherItemsIndex);
                while (iter.hasNext()) {
                    iter.next();
                    auto item = d->m_items.at(iter.value());
                    if (iter.key() != desktopFile && item->quickLauncherIndex() < oldOrder &&
                        item->quickLauncherIndex() >= order && item->hasLauncher()) {
                        item->setQuickLauncherIndex(item->quickLauncherIndex() + 1);
                    }
                }
            }
        }
        d->save();
    } else if(order >= 0) {        //添加新的按钮
        if (!QFile::exists(desktopFile)) {
            return;
        }
        int launcherCount = 0;
        int i = 0;
        for (; i < d->m_items.size(); ++i) {
            if(d->m_items.at(i)->ID() == desktopFile) {
                d->m_items.at(i)->setQuickLauncherIndex(launcherCount);
                d->m_quickLauncherItemsIndex.insert(desktopFile, i);
                break;
            } else if(d->m_items.at(i)->hasLauncher()) {
                ++launcherCount;
            }
        }
        auto moveLauncher = [&](int index){
            for(auto item : d->m_items) {
                if(item->quickLauncherIndex() >= index && item->ID() != desktopFile) {
                    item->setQuickLauncherIndex(item->quickLauncherIndex() + 1);
                }
            }
        };
        //已经显示的图标被固定到任务栏
        if(i < d->m_items.size()) {
            moveLauncher(launcherCount);
        } else {              //新增固定按钮
            auto item = new TaskManagerItem(desktopFile);
            order = qMin(order, d->m_quickLauncherItemsIndex.size() - 1);
            item->setQuickLauncherIndex(order);

            connect(this, &UkuiTaskManager::unReadMessagesNumberUpdate, item, &TaskManagerItem::updateUnreadMessagesNum);
            QObject::connect(item, &TaskManagerItem::dataUpdated, this, [&, item](const QVector<int> &roles){
                QModelIndex changeIndex = index(d->m_items.indexOf(item), 0, QModelIndex());
                Q_EMIT dataChanged(changeIndex, changeIndex, roles);
            });
            item->init();
            beginInsertRows(QModelIndex(), d->m_items.size(), d->m_items.size());
            d->m_items.append(item);
            d->m_quickLauncherItemsIndex.insert(desktopFile, d->m_items.size() - 1);
            endInsertRows();
            moveLauncher(order);
        }
        d->save();
    }
}
void UkuiTaskManager::activateWindowView(const QStringList &winIds)
{
    auto message = QDBusMessage::createMethodCall(HIGHLIGHT_WINDOW_SERVICE, HIGHLIGHT_WINDOW_PATH, HIGHLIGHT_WINDOW_INTERFACE, QStringLiteral("highlightWindows"));
    message << winIds;
    QDBusConnection::sessionBus().asyncCall(message);
}

void UkuiTaskManager::activateWindow(const QString &winId)
{
    WindowManager::activateWindow(winId);
}

QString UkuiTaskManager::windowTitle(const QString &winId)
{
    return WindowManager::windowTitle(winId);
}

QIcon UkuiTaskManager::windowIcon(const QString &winId)
{
    return WindowManager::windowIcon(winId);
}

UkuiTaskManager &UkuiTaskManager::self()
{
    static UkuiTaskManager s_self;
    return s_self;
}

TaskManager::Actions UkuiTaskManager::windowActions(const QString &winId)
{
    if(d->m_windowActions.isEmpty()) {
        //关闭
        auto action = new Action("Close", tr("Close"), QIcon::fromTheme("window-close-symbolic"), Action::Type::Close, winId);
        connect(action, &Action::actionTriggered, this, &UkuiTaskManager::closeWindow);
        d->m_windowActions.append(action);
        //还原
        action = new Action("Restore", tr("Restore"), QIcon::fromTheme("window-restore-symbolic"), Action::Type::Restore, winId);
        connect(action, &Action::actionTriggered, this, &UkuiTaskManager::restoreWindow);
        d->m_windowActions.append(action);
        //最大化
        action = new Action("Maximize", tr("Maximize"), QIcon::fromTheme("window-maximize-symbolic"), Action::Type::Maximize, winId);
        connect(action, &Action::actionTriggered, this, &UkuiTaskManager::maximizeWindow);
        d->m_windowActions.append(action);
        //最小化
        action = new Action("Minimize", tr("Minimize"), QIcon::fromTheme("window-minimize-symbolic"), Action::Type::Minimize, winId);
        connect(action, &Action::actionTriggered, this, &UkuiTaskManager::minimizeWindow);
        d->m_windowActions.append(action);
        //置顶
        action = new Action("Keep above", tr("Keep above"), QIcon::fromTheme("ukui-fixed-symbolic"), Action::Type::KeepAbove, winId);
        connect(action, &Action::actionTriggered, this, &UkuiTaskManager::keepAbove);
        d->m_windowActions.append(action);
        //取消置顶
        action = new Action("Unset keep above", tr("Unset keep above"), QIcon::fromTheme("ukui-unfixed-symbolic"), Action::Type::UnsetKeepAbove, winId);
        connect(action, &Action::actionTriggered, this, &UkuiTaskManager::unsetKeepAbove);
        d->m_windowActions.append(action);
    }
    for (auto action : d->m_windowActions) {
        switch (action->type()) {
            case Action::Close:
                break;
            case Action::Minimize:
                action->setEnabled(!WindowManager::isMinimized(winId));
                break;
            case Action::Maximize:
                action->setEnabled(!WindowManager::isMaximized(winId) || WindowManager::isMinimized(winId));
                break;
            case Action::Restore:
                action->setEnabled(WindowManager::isMaximized(winId) || WindowManager::isMinimized(winId));
                break;
            case Action::KeepAbove:
                action->setEnabled(!WindowManager::isKeepAbove(winId));
                break;
            case Action::UnsetKeepAbove:
                action->setEnabled(WindowManager::isKeepAbove(winId));
                break;
            default:
                break;
        }
    }
    return d->m_windowActions;
}

bool UkuiTaskManager::windowIsActivated(const QString &winId)
{
    return winId == WindowManager::currentActiveWindow();
}

void UkuiTaskManager::execSpecifiedAction(const TaskManager::Action::Type &type, const QString &wid)
{
    switch (type) {
        case Action::Close:
            WindowManager::closeWindow(wid);
            break;
        case Action::Minimize:
            WindowManager::minimizeWindow(wid);
            break;
        case Action::Maximize:
            WindowManager::maximizeWindow(wid);
            break;
        case Action::Restore:
            WindowManager::restoreWindow(wid);
            break;
        case Action::KeepAbove:
        case Action::UnsetKeepAbove:
            WindowManager::keepAboveWindow(wid);
            break;
        default:
            break;
    }
}

void UkuiTaskManager::closeWindow(const QVariant &wid)
{
    WindowManager::closeWindow(wid.toString());
}

void UkuiTaskManager::minimizeWindow(const QVariant &wid)
{
    WindowManager::minimizeWindow(wid.toString());
}

void UkuiTaskManager::maximizeWindow(const QVariant &wid)
{
    WindowManager::maximizeWindow(wid.toString());
}

void UkuiTaskManager::restoreWindow(const QVariant &wid)
{
    WindowManager::restoreWindow(wid.toString());
}

void UkuiTaskManager::keepAbove(const QVariant &wid)
{
    WindowManager::keepAboveWindow(wid.toString());
}

void UkuiTaskManager::unsetKeepAbove(const QVariant &wid)
{
    WindowManager::keepAboveWindow(wid.toString());
}

void UkuiTaskManager::launch(const QModelIndex &index)
{
    if (!index.isValid() || index.row() >= d->m_items.count()) {
        return;
    }
     d->m_items.at(index.row())->newInstanceActionActive();
}
}
#include "moc_ukui-task-manager.cpp"
