#ifndef WORKSPACEWALLPAPER_H
#define WORKSPACEWALLPAPER_H

#include <QObject>
#include <QElapsedTimer>
#include <QHash>
#include <QList>
#include <QString>
#include <QTimer>

class QMenu;
class QProcess;

struct WorkspaceInfo {
    quint32 position = 0; // 0-based from KWin VirtualDesktopManager
    QString id;
    QString name;
};

class WorkspaceWallpaperManager : public QObject
{
    Q_OBJECT
public:
    static WorkspaceWallpaperManager *instance();

    explicit WorkspaceWallpaperManager(QObject *parent = nullptr);
    ~WorkspaceWallpaperManager() override;

    bool isEnabled() const { return m_enabled; }
    void setEnabled(bool enabled);

    QString currentWorkspaceId() const { return m_currentId; }
    int currentWorkspaceIndex() const { return m_currentIndex; } // 1-based
    QList<WorkspaceInfo> workspaces() const { return m_workspaces; }

    QString wallpaperForWorkspace(const QString &id, int index) const;
    void setWallpaperForWorkspace(const QString &id, int index, const QString &path, bool applyIfCurrent = true);
    void clearWallpaperForWorkspace(const QString &id, int index);

    void populateMenu(QMenu *menu);
    void pickWallpaperForWorkspace(const QString &id, int index, const QString &label);

private Q_SLOTS:
    void onCurrentDesktopChanged(const QString &desktopId);
    void onDesktopListChanged();
    void onDconfWatchReadyRead();
    void onExternalWallpaperSync();

private:
    void loadConfig();
    void saveConfig() const;
    QString configFilePath() const;

    void connectKWinDBus();
    void refreshWorkspaces();
    void startDconfWatcher();

    QString readSystemWallpaper() const;
    void applySystemWallpaper(const QString &path);
    void syncWallpaperForCurrentWorkspace();
    int indexForId(const QString &id) const;
    QString nameForId(const QString &id, int fallbackIndex) const;

    bool m_enabled = true;
    QString m_currentId;
    int m_currentIndex = 1; // 1-based
    QList<WorkspaceInfo> m_workspaces;

    QHash<QString, QString> m_byId;
    QHash<int, QString> m_byIndex;

    QProcess *m_dconfWatch = nullptr;
    QTimer m_externalSyncTimer;
    QElapsedTimer m_lastApplyTimer;
    QString m_lastAppliedPath;
};

#endif // WORKSPACEWALLPAPER_H
