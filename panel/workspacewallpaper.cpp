#include "workspacewallpaper.h"

#include <QApplication>
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusMetaType>
#include <QDBusReply>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMenu>
#include <QProcess>
#include <QStandardPaths>

#include <glib.h>

namespace {

constexpr auto kKWinService = "org.ukui.KWin";
constexpr auto kVdmPath = "/VirtualDesktopManager";
constexpr auto kVdmInterface = "org.ukui.KWin.VirtualDesktopManager";
constexpr auto kDconfWallpaperKey = "/org/mate/desktop/background/picture-filename";
constexpr auto kWallpaperSchema = "org.mate.background";
constexpr auto kWallpaperKey = "picture-filename";

struct DBusDesktopEntry {
    quint32 position = 0;
    QString id;
    QString name;
};

const QDBusArgument &operator>>(const QDBusArgument &arg, DBusDesktopEntry &entry)
{
    arg.beginStructure();
    arg >> entry.position >> entry.id >> entry.name;
    arg.endStructure();
    return arg;
}

QDBusArgument &operator<<(QDBusArgument &arg, const DBusDesktopEntry &entry)
{
    arg.beginStructure();
    arg << entry.position << entry.id << entry.name;
    arg.endStructure();
    return arg;
}

QString parseGVariantString(const QByteArray &raw)
{
    const QByteArray trimmed = raw.trimmed();
    if (trimmed.isEmpty())
        return {};
    GError *err = nullptr;
    GVariant *var = g_variant_parse(G_VARIANT_TYPE_STRING, trimmed.constData(), nullptr, nullptr, &err);
    if (var) {
        const gchar *str = g_variant_get_string(var, nullptr);
        QString result = QString::fromUtf8(str ? str : "");
        g_variant_unref(var);
        return result;
    }
    if (err)
        g_error_free(err);
    QString fallback = QString::fromUtf8(trimmed);
    if (fallback.size() >= 2 && fallback.startsWith(QLatin1Char('\'')) && fallback.endsWith(QLatin1Char('\'')))
        fallback = fallback.mid(1, fallback.size() - 2);
    return fallback;
}

WorkspaceWallpaperManager *s_instance = nullptr;

} // namespace

Q_DECLARE_METATYPE(DBusDesktopEntry)
Q_DECLARE_METATYPE(QList<DBusDesktopEntry>)

WorkspaceWallpaperManager *WorkspaceWallpaperManager::instance()
{
    return s_instance;
}

WorkspaceWallpaperManager::WorkspaceWallpaperManager(QObject *parent)
    : QObject(parent)
{
    s_instance = this;
    qDBusRegisterMetaType<DBusDesktopEntry>();
    qDBusRegisterMetaType<QList<DBusDesktopEntry>>();

    m_externalSyncTimer.setSingleShot(true);
    m_externalSyncTimer.setInterval(120);
    connect(&m_externalSyncTimer, &QTimer::timeout, this, &WorkspaceWallpaperManager::onExternalWallpaperSync);

    loadConfig();
    refreshWorkspaces();

    // Seed current workspace with current wallpaper if not bound yet
    const QString currentWall = readSystemWallpaper();
    if (!currentWall.isEmpty() && QFileInfo::exists(currentWall)) {
        if (wallpaperForWorkspace(m_currentId, m_currentIndex).isEmpty()) {
            if (!m_currentId.isEmpty())
                m_byId.insert(m_currentId, currentWall);
            if (m_currentIndex > 0)
                m_byIndex.insert(m_currentIndex, currentWall);
            saveConfig();
        } else if (m_enabled) {
            syncWallpaperForCurrentWorkspace();
        }
    }

    connectKWinDBus();
    startDconfWatcher();
}

WorkspaceWallpaperManager::~WorkspaceWallpaperManager()
{
    if (m_dconfWatch) {
        m_dconfWatch->terminate();
        if (!m_dconfWatch->waitForFinished(300))
            m_dconfWatch->kill();
    }
    if (s_instance == this)
        s_instance = nullptr;
}

QString WorkspaceWallpaperManager::configFilePath() const
{
    const QString configBase = QStandardPaths::writableLocation(QStandardPaths::ConfigLocation);
    return configBase + QStringLiteral("/ukui/workspace-wallpapers.json");
}

void WorkspaceWallpaperManager::loadConfig()
{
    m_byId.clear();
    m_byIndex.clear();
    m_enabled = true;

    QFile file(configFilePath());
    if (!file.open(QIODevice::ReadOnly))
        return;

    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    if (!doc.isObject())
        return;

    const QJsonObject root = doc.object();
    if (root.contains(QStringLiteral("enabled")))
        m_enabled = root.value(QStringLiteral("enabled")).toBool(true);

    const QJsonObject byIdObj = root.value(QStringLiteral("by_id")).toObject();
    for (auto it = byIdObj.begin(); it != byIdObj.end(); ++it) {
        const QString path = it.value().toString();
        if (!path.isEmpty())
            m_byId.insert(it.key(), path);
    }

    const QJsonObject byIndexObj = root.value(QStringLiteral("by_index")).toObject();
    for (auto it = byIndexObj.begin(); it != byIndexObj.end(); ++it) {
        bool ok = false;
        const int idx = it.key().toInt(&ok);
        const QString path = it.value().toString();
        if (ok && idx > 0 && !path.isEmpty())
            m_byIndex.insert(idx, path);
    }
}

void WorkspaceWallpaperManager::saveConfig() const
{
    const QString path = configFilePath();
    QDir().mkpath(QFileInfo(path).absolutePath());

    QJsonObject byIdObj;
    for (auto it = m_byId.cbegin(); it != m_byId.cend(); ++it)
        byIdObj.insert(it.key(), it.value());

    QJsonObject byIndexObj;
    for (auto it = m_byIndex.cbegin(); it != m_byIndex.cend(); ++it)
        byIndexObj.insert(QString::number(it.key()), it.value());

    QJsonObject root;
    root.insert(QStringLiteral("enabled"), m_enabled);
    root.insert(QStringLiteral("by_id"), byIdObj);
    root.insert(QStringLiteral("by_index"), byIndexObj);

    QFile file(path);
    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    }
}

void WorkspaceWallpaperManager::setEnabled(bool enabled)
{
    if (m_enabled == enabled)
        return;
    m_enabled = enabled;
    saveConfig();
    if (m_enabled) {
        refreshWorkspaces();
        syncWallpaperForCurrentWorkspace();
    }
}

void WorkspaceWallpaperManager::connectKWinDBus()
{
    auto bus = QDBusConnection::sessionBus();
    bus.connect(QString::fromLatin1(kKWinService),
                QString::fromLatin1(kVdmPath),
                QString::fromLatin1(kVdmInterface),
                QStringLiteral("currentChanged"),
                this,
                SLOT(onCurrentDesktopChanged(QString)));

    bus.connect(QString::fromLatin1(kKWinService),
                QString::fromLatin1(kVdmPath),
                QString::fromLatin1(kVdmInterface),
                QStringLiteral("countChanged"),
                this,
                SLOT(onDesktopListChanged()));

    bus.connect(QString::fromLatin1(kKWinService),
                QString::fromLatin1(kVdmPath),
                QString::fromLatin1(kVdmInterface),
                QStringLiteral("desktopRemoved"),
                this,
                SLOT(onDesktopListChanged()));
}

void WorkspaceWallpaperManager::refreshWorkspaces()
{
    m_workspaces.clear();

    QDBusInterface props(QString::fromLatin1(kKWinService),
                         QString::fromLatin1(kVdmPath),
                         QStringLiteral("org.freedesktop.DBus.Properties"),
                         QDBusConnection::sessionBus());

    if (props.isValid()) {
        QDBusReply<QVariant> curReply = props.call(QStringLiteral("Get"),
                                                   QString::fromLatin1(kVdmInterface),
                                                   QStringLiteral("current"));
        if (curReply.isValid())
            m_currentId = curReply.value().toString();

        QDBusReply<QVariant> listReply = props.call(QStringLiteral("Get"),
                                                    QString::fromLatin1(kVdmInterface),
                                                    QStringLiteral("desktops"));
        if (listReply.isValid()) {
            const QDBusArgument arg = listReply.value().value<QDBusArgument>();
            QList<DBusDesktopEntry> entries;
            arg >> entries;
            for (const auto &e : entries) {
                WorkspaceInfo info;
                info.position = e.position;
                info.id = e.id;
                info.name = e.name;
                m_workspaces.append(info);
            }
        }
    }

    if (!m_currentId.isEmpty()) {
        m_currentIndex = indexForId(m_currentId);
    } else {
        QDBusInterface kwin(QString::fromLatin1(kKWinService),
                            QStringLiteral("/KWin"),
                            QStringLiteral("org.ukui.KWin"),
                            QDBusConnection::sessionBus());
        QDBusReply<int> desktopReply = kwin.call(QStringLiteral("currentDesktop"));
        if (desktopReply.isValid() && desktopReply.value() > 0)
            m_currentIndex = desktopReply.value();
    }
}

int WorkspaceWallpaperManager::indexForId(const QString &id) const
{
    for (const auto &ws : m_workspaces) {
        if (ws.id == id)
            return static_cast<int>(ws.position) + 1;
    }
    return 1;
}

QString WorkspaceWallpaperManager::nameForId(const QString &id, int fallbackIndex) const
{
    for (const auto &ws : m_workspaces) {
        if (ws.id == id && !ws.name.isEmpty())
            return ws.name;
    }
    return QStringLiteral("桌面 %1").arg(fallbackIndex);
}

void WorkspaceWallpaperManager::startDconfWatcher()
{
    m_dconfWatch = new QProcess(this);
    connect(m_dconfWatch, &QProcess::readyReadStandardOutput,
            this, &WorkspaceWallpaperManager::onDconfWatchReadyRead);
    m_dconfWatch->start(QStringLiteral("dconf"),
                        QStringList{QStringLiteral("watch"), QString::fromLatin1(kDconfWallpaperKey)});
}

void WorkspaceWallpaperManager::onDconfWatchReadyRead()
{
    if (!m_dconfWatch)
        return;
    const QByteArray out = m_dconfWatch->readAllStandardOutput();
    if (out.isEmpty())
        return;
    if (!m_enabled)
        return;
    m_externalSyncTimer.start();
}

void WorkspaceWallpaperManager::onExternalWallpaperSync()
{
    if (!m_enabled)
        return;
    const QString actual = readSystemWallpaper();
    if (actual.isEmpty() || !QFileInfo::exists(actual))
        return;

    // Ignore notifications triggered by our own programmatic switch
    if (m_lastApplyTimer.isValid() && m_lastApplyTimer.elapsed() < 1500 && actual == m_lastAppliedPath)
        return;
    if (m_lastApplyTimer.isValid() && m_lastApplyTimer.elapsed() < 400)
        return;

    refreshWorkspaces();
    const QString existing = wallpaperForWorkspace(m_currentId, m_currentIndex);
    if (existing == actual)
        return;

    if (!m_currentId.isEmpty())
        m_byId.insert(m_currentId, actual);
    if (m_currentIndex > 0)
        m_byIndex.insert(m_currentIndex, actual);
    saveConfig();
    const QString termColorScript = QDir::homePath() + QStringLiteral("/.local/bin/mate-terminal-wallpaper-color");
    if (QFileInfo(termColorScript).isExecutable()) {
        QProcess::startDetached(
            QStringLiteral("/usr/bin/env"),
            QStringList{QStringLiteral("GSETTINGS_BACKEND=dconf"), termColorScript, actual});
    }
    qInfo() << "[WorkspaceWallpaper] Bound external wallpaper for" << m_currentIndex << m_currentId << "->" << actual;
}

void WorkspaceWallpaperManager::onCurrentDesktopChanged(const QString &desktopId)
{
    m_currentId = desktopId;
    int idx = indexForId(desktopId);
    if (idx <= 0 || m_workspaces.isEmpty()) {
        refreshWorkspaces();
        idx = indexForId(m_currentId);
    }
    m_currentIndex = idx;

    if (!m_enabled)
        return;
    syncWallpaperForCurrentWorkspace();
}

void WorkspaceWallpaperManager::onDesktopListChanged()
{
    refreshWorkspaces();
}

QString WorkspaceWallpaperManager::wallpaperForWorkspace(const QString &id, int index) const
{
    if (!id.isEmpty()) {
        const QString p = m_byId.value(id);
        if (!p.isEmpty() && QFileInfo::exists(p))
            return p;
    }
    if (index > 0) {
        const QString p = m_byIndex.value(index);
        if (!p.isEmpty() && QFileInfo::exists(p))
            return p;
    }
    return {};
}

void WorkspaceWallpaperManager::setWallpaperForWorkspace(const QString &id, int index, const QString &path, bool applyIfCurrent)
{
    if (path.isEmpty() || !QFileInfo::exists(path))
        return;
    if (!id.isEmpty())
        m_byId.insert(id, path);
    if (index > 0)
        m_byIndex.insert(index, path);
    saveConfig();

    if (applyIfCurrent && m_enabled && (( !id.isEmpty() && id == m_currentId ) || index == m_currentIndex)) {
        applySystemWallpaper(path);
    }
}

void WorkspaceWallpaperManager::clearWallpaperForWorkspace(const QString &id, int index)
{
    if (!id.isEmpty())
        m_byId.remove(id);
    if (index > 0)
        m_byIndex.remove(index);
    saveConfig();
}

void WorkspaceWallpaperManager::syncWallpaperForCurrentWorkspace()
{
    const QString target = wallpaperForWorkspace(m_currentId, m_currentIndex);
    if (target.isEmpty())
        return;

    // Backfill UUID mapping if matched by index
    if (!m_currentId.isEmpty() && m_byId.value(m_currentId) != target) {
        m_byId.insert(m_currentId, target);
        saveConfig();
    }

    const QString current = readSystemWallpaper();
    if (current == target)
        return;

    applySystemWallpaper(target);
}

QString WorkspaceWallpaperManager::readSystemWallpaper() const
{
    QProcess proc;
    proc.start(QStringLiteral("dconf"),
               QStringList{QStringLiteral("read"), QString::fromLatin1(kDconfWallpaperKey)});
    if (!proc.waitForFinished(1000))
        return {};
    return parseGVariantString(proc.readAllStandardOutput());
}

void WorkspaceWallpaperManager::applySystemWallpaper(const QString &path)
{
    if (path.isEmpty() || !QFileInfo::exists(path))
        return;
    m_lastAppliedPath = path;
    m_lastApplyTimer.restart();

    // ukui-panel in dock mode runs with GSETTINGS_BACKEND=memory, so override to dconf
    QProcess::startDetached(
        QStringLiteral("/usr/bin/env"),
        QStringList{
            QStringLiteral("GSETTINGS_BACKEND=dconf"),
            QStringLiteral("gsettings"),
            QStringLiteral("set"),
            QString::fromLatin1(kWallpaperSchema),
            QString::fromLatin1(kWallpaperKey),
            path
        });

    const QString termColorScript = QDir::homePath() + QStringLiteral("/.local/bin/mate-terminal-wallpaper-color");
    if (QFileInfo(termColorScript).isExecutable()) {
        QProcess::startDetached(
            QStringLiteral("/usr/bin/env"),
            QStringList{QStringLiteral("GSETTINGS_BACKEND=dconf"), termColorScript, path});
    }
}

void WorkspaceWallpaperManager::pickWallpaperForWorkspace(const QString &id, int index, const QString &label)
{
    QString startDir;
    const QString existing = wallpaperForWorkspace(id, index);
    if (!existing.isEmpty()) {
        startDir = QFileInfo(existing).absolutePath();
    } else {
        const QString current = readSystemWallpaper();
        if (!current.isEmpty())
            startDir = QFileInfo(current).absolutePath();
    }
    if (startDir.isEmpty() || !QDir(startDir).exists())
        startDir = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);

    const QString chosen = QFileDialog::getOpenFileName(
        nullptr,
        QStringLiteral("选择「%1」的壁纸").arg(label),
        startDir,
        QStringLiteral("图片文件 (*.jpg *.jpeg *.png *.webp *.bmp);;所有文件 (*)"));
    if (chosen.isEmpty())
        return;

    setWallpaperForWorkspace(id, index, chosen, true);
}

void WorkspaceWallpaperManager::populateMenu(QMenu *menu)
{
    if (!menu)
        return;

    refreshWorkspaces();

    auto *enableAct = menu->addAction(QStringLiteral("启用工作区独立壁纸"));
    enableAct->setCheckable(true);
    enableAct->setChecked(m_enabled);
    connect(enableAct, &QAction::toggled, this, &WorkspaceWallpaperManager::setEnabled);

    menu->addSeparator();

    const QString curId = m_currentId;
    const int curIdx = m_currentIndex;
    const QString curLabel = nameForId(curId, curIdx);

    auto *setCurAct = menu->addAction(QStringLiteral("为当前工作区（%1）选择壁纸...").arg(curLabel));
    connect(setCurAct, &QAction::triggered, this, [this, curId, curIdx, curLabel] {
        QTimer::singleShot(0, this, [this, curId, curIdx, curLabel] {
            pickWallpaperForWorkspace(curId, curIdx, curLabel);
        });
    });

    if (!m_workspaces.isEmpty()) {
        menu->addSeparator();
        for (const auto &ws : qAsConst(m_workspaces)) {
            const int idx = static_cast<int>(ws.position) + 1;
            const QString label = ws.name.isEmpty() ? QStringLiteral("桌面 %1").arg(idx) : ws.name;
            const QString wall = wallpaperForWorkspace(ws.id, idx);
            const QString wallName = wall.isEmpty()
                ? QStringLiteral("未绑定")
                : QFileInfo(wall).fileName();
            const QString prefix = (ws.id == m_currentId) ? QStringLiteral("● ") : QStringLiteral("   ");
            auto *act = menu->addAction(QStringLiteral("%1%2：%3").arg(prefix, label, wallName));
            const QString wsId = ws.id;
            connect(act, &QAction::triggered, this, [this, wsId, idx, label] {
                QTimer::singleShot(0, this, [this, wsId, idx, label] {
                    pickWallpaperForWorkspace(wsId, idx, label);
                });
            });
        }
    }

    if (!wallpaperForWorkspace(curId, curIdx).isEmpty()) {
        menu->addSeparator();
        auto *clearAct = menu->addAction(QStringLiteral("清除当前工作区壁纸绑定"));
        connect(clearAct, &QAction::triggered, this, [this, curId, curIdx] {
            clearWallpaperForWorkspace(curId, curIdx);
        });
    }
}
