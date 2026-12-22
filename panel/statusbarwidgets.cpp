#include "statusbarwidgets.h"
#include "waylandclipboard.h"
#include "windowmanager/windowmanager.h"

#include <QApplication>
#include <QClipboard>
#include <QCursor>
#include <QEvent>
#include <QFile>
#include <QFontMetrics>
#include <QHBoxLayout>
#include <QMenu>
#include <QMimeData>
#include <QPainter>
#include <QPixmap>
#include <QProcess>
#include <QPushButton>
#include <QRegularExpression>
#include <QTextStream>
#include <QToolTip>

StatusBarWidgets::StatusBarWidgets(QWidget *parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_TranslucentBackground);
    setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Expanding);

    m_layout = new QHBoxLayout(this);
    m_layout->setContentsMargins(0, 0, 0, 0);
    m_layout->setSpacing(6);

    auto makePill = [this](const QString &objName) {
        auto *btn = new QPushButton(this);
        btn->setObjectName(objName);
        btn->setFlat(true);
        btn->setFocusPolicy(Qt::NoFocus);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setFixedHeight(26);
        return btn;
    };

    // 1. 当前聚焦应用 / 窗口标题（固定宽度，避免右侧组件随标题长度跳动）
    m_activeWinBtn = makePill(QStringLiteral("StatusActiveWin"));
    m_activeWinBtn->setFixedWidth(210);
    m_activeWinBtn->setCursor(Qt::ArrowCursor);
    m_layout->addWidget(m_activeWinBtn);

    // 2. 系统实时监控（固定宽度，避免网速/百分比位数变化导致跳动）
    m_sysMonBtn = makePill(QStringLiteral("StatusSysMon"));
    m_sysMonBtn->setFixedWidth(280);
    m_sysMonBtn->setToolTip(QStringLiteral("点击打开系统监视器"));
    connect(m_sysMonBtn, &QPushButton::clicked, this, [] {
        QProcess::startDetached(QStringLiteral("/usr/bin/ukui-system-monitor"), {});
    });
    m_layout->addWidget(m_sysMonBtn);

    // 3. 一键截图
    m_screenshotBtn = makePill(QStringLiteral("StatusScreenshot"));
    m_screenshotBtn->setText(QStringLiteral("截图"));
    QIcon shotIcon = QIcon::fromTheme(QStringLiteral("org.flameshot.Flameshot"),
                                      QIcon::fromTheme(QStringLiteral("kylin-screenshot"),
                                                       QIcon::fromTheme(QStringLiteral("applets-screenshooter"))));
    if (!shotIcon.isNull()) {
        m_screenshotBtn->setIcon(shotIcon);
        m_screenshotBtn->setIconSize(QSize(14, 14));
    }
    m_screenshotBtn->setToolTip(QStringLiteral("火焰截图（一键区域截图）"));
    connect(m_screenshotBtn, &QPushButton::clicked, this, &StatusBarWidgets::onScreenshotClicked);
    m_layout->addWidget(m_screenshotBtn);

    // 4. 专注倒计时 / 番茄钟
    m_pomodoroBtn = makePill(QStringLiteral("StatusPomodoro"));
    m_pomodoroBtn->setFixedWidth(74);
    m_pomodoroBtn->setContextMenuPolicy(Qt::CustomContextMenu);
    m_pomodoroBtn->setToolTip(QStringLiteral("左键开始/暂停，右键重置或切换时长"));
    connect(m_pomodoroBtn, &QPushButton::clicked, this, &StatusBarWidgets::onPomodoroClicked);
    connect(m_pomodoroBtn, &QPushButton::customContextMenuRequested, this, &StatusBarWidgets::showPomodoroMenu);
    m_layout->addWidget(m_pomodoroBtn);

    // 5. 最近一条剪贴板预览
    m_clipboardBtn = makePill(QStringLiteral("StatusClipboard"));
    m_clipboardBtn->setFixedWidth(170);
    QIcon clipIcon = QIcon::fromTheme(QStringLiteral("edit-copy"));
    if (!clipIcon.isNull()) {
        m_clipboardBtn->setIcon(clipIcon);
        m_clipboardBtn->setIconSize(QSize(13, 13));
    }
    connect(m_clipboardBtn, &QPushButton::clicked, this, &StatusBarWidgets::onClipboardClicked);
    m_layout->addWidget(m_clipboardBtn);

    // Window tracking
    auto *wm = kdk::WindowManager::self();
    if (wm) {
        connect(wm, &kdk::WindowManager::activeWindowChanged, this, &StatusBarWidgets::updateActiveWindow);
        connect(wm, &kdk::WindowManager::titleChanged, this, [this](const kdk::WindowId &) {
            updateActiveWindow();
        });
        connect(wm, &kdk::WindowManager::windowRemoved, this, [this](const kdk::WindowId &) {
            updateActiveWindow();
        });
    }

    // System monitor timer
    m_sysTimer.setInterval(1000);
    connect(&m_sysTimer, &QTimer::timeout, this, &StatusBarWidgets::updateSystemMonitor);

    // Pomodoro timer
    m_pomoTimer.setInterval(1000);
    connect(&m_pomoTimer, &QTimer::timeout, this, &StatusBarWidgets::onPomodoroTick);

    if (m_showClipboard)
        startClipboardWatcher();

    applyTheme();
    updateActiveWindow();
    updateSystemMonitor();
    updatePomodoroLabel();
    if (!m_wlClipboard || !m_wlClipboard->isAvailable())
        updateClipboardPreview();
    else
        refreshClipboardButton(QStringLiteral("剪贴板空"), QStringLiteral("点击查看剪贴板历史"));

    if (m_showSysMonitor)
        m_sysTimer.start();
}

bool StatusBarWidgets::isRemoteDesktopActive()
{
    const kdk::WindowId wid = kdk::WindowManager::currentActiveWindow();
    if (!wid.isValid() || wid.toUInt() == 0)
        return false;
    const QString group = kdk::WindowManager::getWindowGroup(wid).toLower();
    const QString title = kdk::WindowManager::getWindowTitle(wid).toLower();
    static const QStringList kRemoteDesktopKeywords = {
        QStringLiteral("remmina"),
        QStringLiteral("krdc"),
        QStringLiteral("hdpclient"),
        QStringLiteral("cloudclient"),
        QStringLiteral("qrdclient"),
        QStringLiteral("fusionaccess"),
        QStringLiteral("remote-viewer"),
        QStringLiteral("spicy"),
        QStringLiteral("wfica"),
        QStringLiteral("vdi"),
        QStringLiteral("usmartview"),
        QStringLiteral("vmware"),
        QStringLiteral("qemu"),
        QStringLiteral("freerdp"),
        QStringLiteral("rdesktop"),
        QStringLiteral("rustdesk"),
        QStringLiteral("todesk"),
        QStringLiteral("sunlogin"),
        QStringLiteral("cmosclouddesktop"),
    };
    for (const QString &kw : kRemoteDesktopKeywords) {
        if (group.contains(kw) || title.contains(kw))
            return true;
    }
    return false;
}

void StatusBarWidgets::startClipboardWatcher()
{
    if (m_wlClipboard)
        return;

    m_wlClipboard = new WaylandClipboard(this);
    if (m_wlClipboard->isAvailable()) {
        m_wlClipboard->setIgnorePredicate(&StatusBarWidgets::isRemoteDesktopActive);
        connect(m_wlClipboard, &WaylandClipboard::textCopied, this, &StatusBarWidgets::recordClipboardText);
        connect(m_wlClipboard, &WaylandClipboard::imageCopied, this, [this] {
            m_lastClipText.clear();
            refreshClipboardButton(QStringLiteral("[图片]"), QStringLiteral("剪贴板中为图片内容"));
        });
    } else {
        delete m_wlClipboard;
        m_wlClipboard = nullptr;
        if (auto *cb = QApplication::clipboard()) {
            connect(cb, &QClipboard::dataChanged, this, &StatusBarWidgets::updateClipboardPreview, Qt::UniqueConnection);
        }
    }
}

void StatusBarWidgets::stopClipboardWatcher()
{
    if (m_wlClipboard) {
        delete m_wlClipboard;
        m_wlClipboard = nullptr;
    }
    if (auto *cb = QApplication::clipboard()) {
        disconnect(cb, &QClipboard::dataChanged, this, &StatusBarWidgets::updateClipboardPreview);
    }
}

bool StatusBarWidgets::hasAnyVisible() const
{
    return m_showActiveWindow || m_showSysMonitor || m_showScreenshot || m_showPomodoro || m_showClipboard;
}

void StatusBarWidgets::setShowActiveWindow(bool show)
{
    m_showActiveWindow = show;
    m_activeWinBtn->setVisible(show);
    if (show)
        updateActiveWindow();
    setVisible(hasAnyVisible());
    emit layoutUpdated();
}

void StatusBarWidgets::setShowSysMonitor(bool show)
{
    m_showSysMonitor = show;
    m_sysMonBtn->setVisible(show);
    if (show) {
        updateSystemMonitor();
        if (!m_sysTimer.isActive())
            m_sysTimer.start();
    } else {
        m_sysTimer.stop();
    }
    setVisible(hasAnyVisible());
    emit layoutUpdated();
}

void StatusBarWidgets::setShowScreenshot(bool show)
{
    m_showScreenshot = show;
    m_screenshotBtn->setVisible(show);
    setVisible(hasAnyVisible());
    emit layoutUpdated();
}

void StatusBarWidgets::setShowPomodoro(bool show)
{
    m_showPomodoro = show;
    m_pomodoroBtn->setVisible(show);
    setVisible(hasAnyVisible());
    emit layoutUpdated();
}

void StatusBarWidgets::setShowClipboard(bool show)
{
    m_showClipboard = show;
    m_clipboardBtn->setVisible(show);
    if (show) {
        startClipboardWatcher();
        updateClipboardPreview();
    } else {
        stopClipboardWatcher();
    }
    setVisible(hasAnyVisible());
    emit layoutUpdated();
}

bool StatusBarWidgets::event(QEvent *event)
{
    if (event->type() == QEvent::PaletteChange || event->type() == QEvent::ApplicationPaletteChange) {
        applyTheme();
    }
    return QWidget::event(event);
}

void StatusBarWidgets::applyTheme()
{
    const bool dark = palette().color(QPalette::Window).lightness() < 128;
    const QString textColor = dark ? QStringLiteral("#f2f5fa") : QStringLiteral("#18202c");
    const QString pillBg = dark ? QStringLiteral("rgba(255, 255, 255, 0.11)")
                                : QStringLiteral("rgba(255, 255, 255, 0.44)");
    const QString pillHover = dark ? QStringLiteral("rgba(255, 255, 255, 0.20)")
                                   : QStringLiteral("rgba(255, 255, 255, 0.68)");
    const QString pillBorder = dark ? QStringLiteral("rgba(255, 255, 255, 0.16)")
                                    : QStringLiteral("rgba(255, 255, 255, 0.62)");

    const QString css = QStringLiteral(
        "QPushButton {"
        "  color: %1;"
        "  background: %2;"
        "  border: 1px solid %3;"
        "  border-radius: 13px;"
        "  padding: 2px 9px;"
        "  font-size: 12px;"
        "}"
        "QPushButton:hover {"
        "  background: %4;"
        "}"
        "QPushButton#StatusActiveWin {"
        "  background: transparent;"
        "  border: none;"
        "  font-weight: 600;"
        "  padding: 2px 6px;"
        "  text-align: left;"
        "}"
        "QPushButton#StatusActiveWin:hover {"
        "  background: %2;"
        "}"
        "QPushButton#StatusClipboard {"
        "  text-align: left;"
        "}"
    ).arg(textColor, pillBg, pillBorder, pillHover);

    setStyleSheet(css);
    m_activeWinBtn->setIcon(makeDotIcon(QColor(16, 185, 129)));
    m_activeWinBtn->setIconSize(QSize(8, 8));
    updatePomodoroLabel();
}

QIcon StatusBarWidgets::makeDotIcon(const QColor &color)
{
    QPixmap pm(8, 8);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.setBrush(color);
    p.drawEllipse(1, 1, 6, 6);
    return QIcon(pm);
}

void StatusBarWidgets::updateActiveWindow()
{
    if (!m_showActiveWindow)
        return;

    const kdk::WindowId wid = kdk::WindowManager::currentActiveWindow();
    QString label = QStringLiteral("桌面");
    QString fullTip = label;

    if (wid.isValid() && wid.toUInt() != 0) {
        const QString title = kdk::WindowManager::getWindowTitle(wid).trimmed();
        const QString group = kdk::WindowManager::getWindowGroup(wid).trimmed();
        if (!title.isEmpty()) {
            if (!group.isEmpty() && !title.contains(group, Qt::CaseInsensitive)
                && group.compare(QStringLiteral("ukui-panel"), Qt::CaseInsensitive) != 0) {
                fullTip = group + QStringLiteral(" · ") + title;
            } else {
                fullTip = title;
            }
            label = fullTip;
        } else if (!group.isEmpty()) {
            fullTip = group;
            label = group;
        }
    }

    QFontMetrics fm(m_activeWinBtn->font());
    m_activeWinBtn->setText(fm.elidedText(label, Qt::ElideRight, 180));
    m_activeWinBtn->setToolTip(fullTip);
}

QString StatusBarWidgets::formatSpeed(double bytesPerSec)
{
    if (bytesPerSec < 0.0)
        bytesPerSec = 0.0;
    if (bytesPerSec < 1024.0)
        return QString::number(qRound(bytesPerSec)) + QStringLiteral("B");
    const double kb = bytesPerSec / 1024.0;
    if (kb < 10.0)
        return QString::number(kb, 'f', 1) + QStringLiteral("KB");
    if (kb < 1024.0)
        return QString::number(qRound(kb)) + QStringLiteral("KB");
    const double mb = kb / 1024.0;
    if (mb < 100.0)
        return QString::number(mb, 'f', 1) + QStringLiteral("MB");
    if (mb < 1024.0)
        return QString::number(qRound(mb)) + QStringLiteral("MB");
    const double gb = mb / 1024.0;
    return QString::number(gb, 'f', 1) + QStringLiteral("GB");
}

static bool isActiveNetworkInterface(const QString &iface)
{
    if (iface.isEmpty() || iface == QStringLiteral("lo"))
        return false;
    static const QStringList kIgnoredPrefixes = {
        QStringLiteral("docker"),
        QStringLiteral("veth"),
        QStringLiteral("br-"),
        QStringLiteral("virbr"),
        QStringLiteral("dummy"),
        QStringLiteral("sit"),
        QStringLiteral("ip_vti"),
        QStringLiteral("ip6"),
    };
    for (const QString &prefix : kIgnoredPrefixes) {
        if (iface.startsWith(prefix))
            return false;
    }

    QFile stateFile(QStringLiteral("/sys/class/net/%1/operstate").arg(iface));
    if (!stateFile.open(QIODevice::ReadOnly | QIODevice::Text))
        return false;
    const QByteArray state = stateFile.readAll().trimmed();
    if (state == "up")
        return true;
    if (state == "unknown") {
        // Virtual tunnel interfaces (e.g. tun/wg/ppp) often report "unknown" while active.
        QFile flagsFile(QStringLiteral("/sys/class/net/%1/flags").arg(iface));
        if (flagsFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
            bool ok = false;
            const unsigned int flags = QString::fromLatin1(flagsFile.readAll().trimmed()).toUInt(&ok, 0);
            // IFF_UP (0x1) | IFF_RUNNING (0x40)
            return ok && ((flags & 0x41u) == 0x41u);
        }
    }
    return false;
}

void StatusBarWidgets::updateSystemMonitor()
{
    if (!m_showSysMonitor)
        return;

    // CPU usage from /proc/stat
    int cpuPct = 0;
    QFile statFile(QStringLiteral("/proc/stat"));
    if (statFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        const QByteArray content = statFile.readAll();
        const int nl = content.indexOf('\n');
        const QString line = QString::fromLatin1(nl >= 0 ? content.left(nl) : content).trimmed();
        const QStringList parts = line.split(QRegularExpression(QStringLiteral("\\s+")), QString::SkipEmptyParts);
        if (parts.size() >= 5 && parts[0] == QStringLiteral("cpu")) {
            quint64 total = 0;
            for (int i = 1; i < parts.size(); ++i)
                total += parts[i].toULongLong();
            quint64 idle = parts[4].toULongLong() + (parts.size() > 5 ? parts[5].toULongLong() : 0);
            if (m_prevCpuTotal > 0 && total > m_prevCpuTotal) {
                const quint64 dt = total - m_prevCpuTotal;
                const quint64 di = (idle >= m_prevCpuIdle) ? (idle - m_prevCpuIdle) : 0;
                cpuPct = qBound(0, int((dt - di) * 100 / dt), 100);
            }
            m_prevCpuTotal = total;
            m_prevCpuIdle = idle;
        }
    }

    // Memory usage from /proc/meminfo (readAll avoids QFile::atEnd() returning true on 0-size /proc files)
    int memPct = 0;
    QFile memFile(QStringLiteral("/proc/meminfo"));
    if (memFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        quint64 memTotal = 0;
        quint64 memAvail = 0;
        const QList<QByteArray> lines = memFile.readAll().split('\n');
        for (const QByteArray &raw : lines) {
            if (raw.startsWith("MemTotal:")) {
                memTotal = QString::fromLatin1(raw).split(QRegularExpression(QStringLiteral("\\s+")), QString::SkipEmptyParts).value(1).toULongLong();
            } else if (raw.startsWith("MemAvailable:")) {
                memAvail = QString::fromLatin1(raw).split(QRegularExpression(QStringLiteral("\\s+")), QString::SkipEmptyParts).value(1).toULongLong();
            }
            if (memTotal > 0 && memAvail > 0)
                break;
        }
        if (memTotal > 0 && memAvail <= memTotal)
            memPct = qBound(0, int((memTotal - memAvail) * 100 / memTotal), 100);
    }

    // Network speed from /proc/net/dev (only active non-virtual interfaces)
    quint64 rxBytes = 0;
    quint64 txBytes = 0;
    QFile netFile(QStringLiteral("/proc/net/dev"));
    if (netFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        const QList<QByteArray> lines = netFile.readAll().split('\n');
        for (int i = 2; i < lines.size(); ++i) {
            const QString line = QString::fromLatin1(lines[i]).trimmed();
            const int colon = line.indexOf(QLatin1Char(':'));
            if (colon <= 0)
                continue;
            const QString iface = line.left(colon).trimmed();
            if (!isActiveNetworkInterface(iface))
                continue;
            const QStringList nums = line.mid(colon + 1).split(QRegularExpression(QStringLiteral("\\s+")), QString::SkipEmptyParts);
            if (nums.size() >= 9) {
                rxBytes += nums[0].toULongLong();
                txBytes += nums[8].toULongLong();
            }
        }
    }

    double rxRate = 0.0;
    double txRate = 0.0;
    if (m_hasNetSample) {
        rxRate = (rxBytes >= m_prevNetRx) ? double(rxBytes - m_prevNetRx) : 0.0;
        txRate = (txBytes >= m_prevNetTx) ? double(txBytes - m_prevNetTx) : 0.0;
    }
    m_prevNetRx = rxBytes;
    m_prevNetTx = txBytes;
    m_hasNetSample = true;

    m_sysMonBtn->setText(QStringLiteral("CPU %1% · 内存 %2% · ↓%3 ↑%4")
                             .arg(cpuPct)
                             .arg(memPct)
                             .arg(formatSpeed(rxRate), formatSpeed(txRate)));
    emit layoutUpdated();
}

void StatusBarWidgets::onScreenshotClicked()
{
    if (QFile::exists(QStringLiteral("/usr/share/flameshot/flameshot"))) {
        QStringList args = {
            QStringLiteral("-u"), QStringLiteral("WAYLAND_DISPLAY"),
            QStringLiteral("QT_QPA_PLATFORM=xcb"),
            QStringLiteral("XDG_SESSION_TYPE=x11"),
        };
        if (qEnvironmentVariableIsEmpty("DISPLAY"))
            args << QStringLiteral("DISPLAY=:0");
        args << QStringLiteral("/usr/share/flameshot/flameshot") << QStringLiteral("gui");
        QProcess::startDetached(QStringLiteral("/usr/bin/env"), args);
    } else {
        QProcess::startDetached(QStringLiteral("/usr/bin/kylin-screenshot"), {QStringLiteral("gui")});
    }
}

void StatusBarWidgets::updatePomodoroLabel()
{
    const int mins = m_pomoRemainingSec / 60;
    const int secs = m_pomoRemainingSec % 60;
    m_pomodoroBtn->setText(QStringLiteral("%1:%2")
                               .arg(mins, 2, 10, QLatin1Char('0'))
                               .arg(secs, 2, 10, QLatin1Char('0')));
    const QColor dotColor = m_pomoRunning ? QColor(239, 68, 68) : QColor(244, 114, 182);
    m_pomodoroBtn->setIcon(makeDotIcon(dotColor));
    m_pomodoroBtn->setIconSize(QSize(8, 8));
}

void StatusBarWidgets::setPomodoroMinutes(int minutes)
{
    m_pomoTimer.stop();
    m_pomoRunning = false;
    m_pomoDurationSec = minutes * 60;
    m_pomoRemainingSec = m_pomoDurationSec;
    updatePomodoroLabel();
}

void StatusBarWidgets::onPomodoroClicked()
{
    if (m_pomoRunning) {
        m_pomoTimer.stop();
        m_pomoRunning = false;
    } else {
        if (m_pomoRemainingSec <= 0)
            m_pomoRemainingSec = m_pomoDurationSec;
        m_pomoRunning = true;
        m_pomoTimer.start();
    }
    updatePomodoroLabel();
}

void StatusBarWidgets::onPomodoroTick()
{
    if (m_pomoRemainingSec > 0) {
        --m_pomoRemainingSec;
        updatePomodoroLabel();
    }
    if (m_pomoRemainingSec <= 0) {
        m_pomoTimer.stop();
        m_pomoRunning = false;
        m_pomoRemainingSec = m_pomoDurationSec;
        updatePomodoroLabel();
        QProcess::startDetached(QStringLiteral("/usr/bin/notify-send"),
                                {QStringLiteral("-a"), QStringLiteral("专注番茄钟"),
                                 QStringLiteral("专注时间到"),
                                 QStringLiteral("本轮倒计时已完成，休息一下吧！")});
    }
}

void StatusBarWidgets::showPomodoroMenu(const QPoint &pos)
{
    QMenu menu(this);
    menu.addAction(m_pomoRunning ? QStringLiteral("暂停倒计时") : QStringLiteral("开始倒计时"),
                   this, &StatusBarWidgets::onPomodoroClicked);
    menu.addAction(QStringLiteral("重置"), this, [this] {
        setPomodoroMinutes(m_pomoDurationSec / 60);
    });
    menu.addSeparator();
    for (int mins : {5, 15, 25, 45}) {
        const QString title = (mins == 5)
            ? QStringLiteral("5 分钟短休")
            : QStringLiteral("%1 分钟专注").arg(mins);
        menu.addAction(title, this, [this, mins] { setPomodoroMinutes(mins); });
    }
    menu.exec(m_pomodoroBtn->mapToGlobal(pos));
}

void StatusBarWidgets::refreshClipboardButton(const QString &preview, const QString &tooltip)
{
    if (!m_clipboardBtn)
        return;
    QFontMetrics fm(m_clipboardBtn->font());
    m_clipboardBtn->setText(fm.elidedText(preview, Qt::ElideRight, 132));
    m_clipboardBtn->setToolTip(QStringLiteral("点击查看剪贴板历史（共 %1 条）：\n%2")
                                   .arg(m_clipHistory.size())
                                   .arg(tooltip));
}

void StatusBarWidgets::recordClipboardText(const QString &raw)
{
    QString oneLine = raw;
    oneLine.replace(QRegularExpression(QStringLiteral("[\\r\\n\\t]+")), QStringLiteral(" "));
    oneLine = oneLine.trimmed();
    if (oneLine.isEmpty())
        return;

    m_lastClipText = raw;
    m_clipHistory.removeAll(raw);
    m_clipHistory.prepend(raw);
    while (m_clipHistory.size() > kMaxClipHistory)
        m_clipHistory.removeLast();

    const QString tooltip = raw.size() > 500 ? raw.left(500) + QStringLiteral("…") : raw;
    refreshClipboardButton(oneLine, tooltip);
}

void StatusBarWidgets::updateClipboardPreview()
{
    if (m_ignoreClipboardChange)
        return;

    if (m_wlClipboard && m_wlClipboard->isAvailable()) {
        if (!m_lastClipText.isEmpty()) {
            QString oneLine = m_lastClipText;
            oneLine.replace(QRegularExpression(QStringLiteral("[\\r\\n\\t]+")), QStringLiteral(" "));
            oneLine = oneLine.trimmed();
            const QString tooltip = m_lastClipText.size() > 500
                ? m_lastClipText.left(500) + QStringLiteral("…")
                : m_lastClipText;
            refreshClipboardButton(oneLine.isEmpty() ? QStringLiteral("剪贴板空") : oneLine, tooltip);
        } else {
            refreshClipboardButton(QStringLiteral("剪贴板空"), QStringLiteral("暂无剪贴板记录"));
        }
        return;
    }

    auto *cb = QApplication::clipboard();
    if (cb) {
        const QMimeData *mime = cb->mimeData();
        if (mime && mime->hasText()) {
            recordClipboardText(mime->text());
            return;
        }
        if (mime && mime->hasImage()) {
            m_lastClipText.clear();
            refreshClipboardButton(QStringLiteral("[图片]"), QStringLiteral("剪贴板中为图片内容"));
            return;
        }
    }
    m_lastClipText.clear();
    refreshClipboardButton(QStringLiteral("剪贴板空"), QStringLiteral("剪贴板空"));
}

void StatusBarWidgets::onClipboardClicked()
{
    auto *menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    menu->setToolTipsVisible(true);

    if (m_clipHistory.isEmpty()) {
        auto *emptyAct = menu->addAction(QStringLiteral("暂无剪贴板历史"));
        emptyAct->setEnabled(false);
    } else {
        auto *header = menu->addAction(QStringLiteral("剪贴板历史（点击重新复制）"));
        header->setEnabled(false);
        menu->addSeparator();

        QFontMetrics fm(menu->font());
        for (int i = 0; i < m_clipHistory.size(); ++i) {
            const QString raw = m_clipHistory.at(i);
            QString oneLine = raw;
            oneLine.replace(QRegularExpression(QStringLiteral("[\\r\\n\\t]+")), QStringLiteral(" "));
            oneLine = oneLine.trimmed();
            const QString label = QStringLiteral("%1. %2")
                                      .arg(i + 1)
                                      .arg(fm.elidedText(oneLine, Qt::ElideRight, 320));
            QString escapedLabel = label;
            escapedLabel.replace(QLatin1Char('&'), QStringLiteral("&&"));
            auto *act = menu->addAction(escapedLabel);
            act->setToolTip(raw.size() > 500 ? raw.left(500) + QStringLiteral("…") : raw);
            connect(act, &QAction::triggered, this, [this, raw] {
                bool ok = false;
                if (m_wlClipboard && m_wlClipboard->isAvailable())
                    ok = m_wlClipboard->setText(raw);
                if (!ok) {
                    if (auto *cb = QApplication::clipboard()) {
                        m_ignoreClipboardChange = true;
                        cb->setText(raw);
                        m_ignoreClipboardChange = false;
                    }
                }
                recordClipboardText(raw);
            });
        }

        menu->addSeparator();
        menu->addAction(QStringLiteral("清空历史记录"), this, [this] {
            m_clipHistory.clear();
            m_lastClipText.clear();
            refreshClipboardButton(QStringLiteral("剪贴板空"), QStringLiteral("剪贴板历史已清空"));
        });
    }

    const QPoint popupPos = m_clipboardBtn->mapToGlobal(QPoint(0, m_clipboardBtn->height() + 4));
    menu->popup(popupPos);
}
