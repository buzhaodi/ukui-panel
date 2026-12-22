#ifndef STATUSBARWIDGETS_H
#define STATUSBARWIDGETS_H

#include <QWidget>
#include <QTimer>
#include <QString>

class QHBoxLayout;
class QPushButton;
class QLabel;
class WaylandClipboard;

class StatusBarWidgets : public QWidget
{
    Q_OBJECT
public:
    explicit StatusBarWidgets(QWidget *parent = nullptr);
    ~StatusBarWidgets() override = default;

    void setShowActiveWindow(bool show);
    void setShowSysMonitor(bool show);
    void setShowScreenshot(bool show);
    void setShowPomodoro(bool show);
    void setShowClipboard(bool show);

    bool showActiveWindow() const { return m_showActiveWindow; }
    bool showSysMonitor() const { return m_showSysMonitor; }
    bool showScreenshot() const { return m_showScreenshot; }
    bool showPomodoro() const { return m_showPomodoro; }
    bool showClipboard() const { return m_showClipboard; }

    bool hasAnyVisible() const;

Q_SIGNALS:
    void layoutUpdated();

protected:
    bool event(QEvent *event) override;

private Q_SLOTS:
    void updateActiveWindow();
    void updateSystemMonitor();
    void onScreenshotClicked();
    void onPomodoroClicked();
    void onPomodoroTick();
    void showPomodoroMenu(const QPoint &pos);
    void updateClipboardPreview();
    void onClipboardClicked();

private:
    void applyTheme();
    void updatePomodoroLabel();
    void setPomodoroMinutes(int minutes);
    void recordClipboardText(const QString &raw);
    void refreshClipboardButton(const QString &preview, const QString &tooltip);
    void startClipboardWatcher();
    void stopClipboardWatcher();
    static bool isRemoteDesktopActive();
    static QString formatSpeed(double bytesPerSec);
    static QIcon makeDotIcon(const QColor &color);

    QHBoxLayout *m_layout = nullptr;
    QPushButton *m_activeWinBtn = nullptr;
    QPushButton *m_sysMonBtn = nullptr;
    QPushButton *m_screenshotBtn = nullptr;
    QPushButton *m_pomodoroBtn = nullptr;
    QPushButton *m_clipboardBtn = nullptr;

    QTimer m_sysTimer;
    QTimer m_pomoTimer;

    bool m_showActiveWindow = true;
    bool m_showSysMonitor = true;
    bool m_showScreenshot = true;
    bool m_showPomodoro = true;
    bool m_showClipboard = true;

    // CPU & network deltas
    quint64 m_prevCpuTotal = 0;
    quint64 m_prevCpuIdle = 0;
    quint64 m_prevNetRx = 0;
    quint64 m_prevNetTx = 0;
    bool m_hasNetSample = false;

    // Pomodoro state
    int m_pomoDurationSec = 25 * 60;
    int m_pomoRemainingSec = 25 * 60;
    bool m_pomoRunning = false;

    // Clipboard state
    WaylandClipboard *m_wlClipboard = nullptr;
    QString m_lastClipText;
    QStringList m_clipHistory;
    bool m_ignoreClipboardChange = false;
    static constexpr int kMaxClipHistory = 20;
};

#endif // STATUSBARWIDGETS_H
