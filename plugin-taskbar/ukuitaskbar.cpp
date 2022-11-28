/* BEGIN_COMMON_COPYRIGHT_HEADER
 * (c)LGPL2+
 *
 * Copyright: 2011 Razor team
 *            2014 LXQt team
 * Authors:
 *   Alexander Sokoloff <sokoloff.a@gmail.com>
 *   Maciej Płaza <plaza.maciej@gmail.com>
 *   Kuzma Shapran <kuzma.shapran@gmail.com>
 *
 * Copyright: 2019 Tianjin KYLIN Information Technology Co., Ltd. *
 *
 * This program or library is free software; you can redistribute it
 * and/or modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.

 * You should have received a copy of the GNU Lesser General
 * Public License along with this library; if not, write to the
 * Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301 USA
 *
 * END_COMMON_COPYRIGHT_HEADER */

#include <QApplication>
#include <QDebug>
#include <QSignalMapper>
#include <QToolButton>
#include <QSettings>
#include <QList>
#include <QMimeData>
#include <QWheelEvent>
#include <QFlag>
#include <QtX11Extras/QX11Info>
#include <QDebug>
#include <QTimer>
#include <XdgDesktopFile>
#include <XdgIcon>
#include <QMessageBox>
#include <QPainterPath>
#include <unistd.h>
#include <sys/utsname.h>
#include "../panel/common/ukuigridlayout.h"

#include "ukuitaskbar.h"
#include "ukuitaskgroup.h"
#include "quicklaunchaction.h"
#define PANEL_SETTINGS     "org.ukui.panel.settings"
#define PANEL_CONFIG_PATH  "/usr/share/ukui/ukui-panel/panel-commission.ini"
#define PANEL_POSITION_KEY  "panelposition"
using namespace UKUi;
/************************************************

************************************************/
UKUITaskBar::UKUITaskBar(IUKUIPanelPlugin *plugin, QWidget *parent) :
    QScrollArea(parent),
    m_buttonStyle(Qt::ToolButtonIconOnly),
    m_buttonWidth(400),
    m_buttonHeight(100),
    m_showDesktopNum(0),
    m_autoRotate(true),
    m_groupingEnabled(true),
    m_plugin(plugin),
    m_ignoreWindow(),
    m_placeHolder(new QWidget(this)),
    m_style(new LeftAlignedTextStyle()),
    m_maskImg(new QImage()),
    m_beginMaskLabel(new QLabel(this)),
    m_endMaskLabel(new QLabel(this))
{
    m_allFrame=new QWidget(this);
    m_allFrame->setAttribute(Qt::WA_TranslucentBackground);

    this->setWidget(m_allFrame);
    this->horizontalScrollBar()->setVisible(false);
    this->verticalScrollBar()->setVisible(false);
    this->setFrameShape(QFrame::NoFrame);//去掉边框
    this->setWidgetResizable(true);
    //临时方案解决任务栏出现滚动时有滑动条区域遮挡图标,待滚动提示样式确认后再进行替换
    horizontalScrollBar()->setStyleSheet("QScrollBar {height:0px;}");
    verticalScrollBar()->setStyleSheet("QScrollBar {width:0px;}");

    QPalette pal = this->palette();
    pal.setBrush(QPalette::Window, QColor(Qt::transparent));
    this->setPalette(pal);

    m_layout = new UKUi::GridLayout(m_allFrame);
    m_allFrame->setLayout(m_layout);
    m_layout->setMargin(0);
    m_layout->setStretch(UKUi::GridLayout::StretchHorizontal | UKUi::GridLayout::StretchVertical);

    m_placeHolder->setMinimumSize(1,1);
    m_placeHolder->setMaximumSize(QWIDGETSIZE_MAX,QWIDGETSIZE_MAX);
    m_placeHolder->setSizePolicy(QSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding));

    QString filename = QString::fromLocal8Bit(PANEL_CONFIG_PATH);
    QSettings settings(filename, QSettings::IniFormat);
    settings.setIniCodec("UTF-8");
    settings.beginGroup("IgnoreWindow");
    m_ignoreWindow = settings.value("ignoreWindow", "").toStringList();
    settings.endGroup();

    m_interface = new QDBusInterface("com.kylin.kydevmonit.hedronclient","/kydevmonit/hedronclient",
                                    "com.kylin.kydevmonit.hedronclient",
                                    QDBusConnection::systemBus(),this);
    if (m_interface->isValid()) {
        QDBusReply<QString> replay = m_interface->call("get_application_control_mode");
        m_mode = replay;

        QDBusReply<QStringList> list = m_interface->call("get_application_control_list");
        m_controlAppList = list;
    }
    QDBusConnection::systemBus().connect(QString("com.kylin.kydevmonit.hedronclient"),
                                          QString("/com/kylin/kydevmonit/hedron_single"),
                                          QString("com.kylin.kydevmonit.hedronsingle"),
                                          QString("application_control_mode_signal"),
                                          this,
                                          SLOT(securityControlApps(QString))
                                          );


    //往任务栏中加入快速启动按钮
//    refreshQuickLaunch();
    securityControlApps(m_mode);

    settingsChanged();
    setAcceptDrops(true);

    const QByteArray id(PANEL_SETTINGS);
    if (QGSettings::isSchemaInstalled(id)) {
        m_settings=new QGSettings(id);
    }

    m_androidIconHash = matchAndroidIcon();

    const QByteArray id_Theme("org.ukui.style");
    if (QGSettings::isSchemaInstalled(id_Theme)) {
        m_changeTheme = new QGSettings(id_Theme);
    }
    connect(m_changeTheme, &QGSettings::changed, this, [=] (const QString &key) {
                if (key=="iconThemeName") {
                    for(auto it= m_knownWindows.begin(); it != m_knownWindows.end();it++) {
                        UKUITaskGroup *group = it.value();
                        group->updateIcon();
                    }
                }
            });

    connect(KWindowSystem::self(), static_cast<void (KWindowSystem::*)(WId, NET::Properties, NET::Properties2)>(&KWindowSystem::windowChanged)
            , this, &UKUITaskBar::onWindowChanged);
    connect(KWindowSystem::self(), &KWindowSystem::windowAdded, this, &UKUITaskBar::onWindowAdded);
    connect(KWindowSystem::self(), &KWindowSystem::windowRemoved, this, &UKUITaskBar::onWindowRemoved);
    connect(KWindowSystem::self(), SIGNAL(currentDesktopChanged(int)), this, SLOT(onDesktopChanged()));

    saveSettings();

    /**/
    QDBusConnection::sessionBus().unregisterService("com.ukui.panel.plugins.service");
    QDBusConnection::sessionBus().registerService("com.ukui.panel.plugins.service");
    QDBusConnection::sessionBus().registerObject("/taskbar/click", this,QDBusConnection :: ExportAllSlots | QDBusConnection :: ExportAllSignals);

    QDBusConnection::sessionBus().connect(QString(), QString("/taskbar/quicklaunch"), "org.ukui.panel.taskbar", "AddToTaskbar", this, SLOT(addToTaskbar(QString)));
    QDBusConnection::sessionBus().connect(QString(), QString("/taskbar/quicklaunch"), "org.ukui.panel.taskbar", "RemoveFromTaskbar", this, SLOT(removeFromTaskbar(QString)));

    /*监听系统应用的目录以及安卓兼容应用的目录*/
    m_fsWatcher=new QFileSystemWatcher(this);
    m_fsWatcher->addPath(m_desfktopFilePath);
    m_fsWatcher->addPath(m_androidDesktopFilePath);
    directoryUpdated(m_desfktopFilePath);
    directoryUpdated(m_androidDesktopFilePath);
    connect(m_fsWatcher,&QFileSystemWatcher::directoryChanged,[this](){
        directoryUpdated(m_desfktopFilePath);
        directoryUpdated(m_androidDesktopFilePath);
    });

    //xc平板监听平板模式下任务栏固定应用改变
    QDBusConnection::sessionBus().connect("com.kylin.statusmanager.interface","/",
                             "com.kylin.statusmanager.interface","mode_change_signal",
                             this,SLOT(readPanelConfig(bool)));

    if (m_layout->count() == 0) {
        m_layout->addWidget(m_placeHolder);
    } else {
        m_placeHolder->setFixedSize(0,0);
    }

    QDBusConnection::sessionBus().connect(QString(), QString("/"), "com.ukui.panel", "event", this, SLOT(wlKwinSigHandler(quint32,int, QString, QString)));

    initMaskUI();
    connect(m_changeTheme, &QGSettings::changed, this, [=] (const QString &key) {
        if (key==STYLE_NAME) {
            initMaskUI();
        }
    });
    const QByteArray id_panelposition(PANEL_SETTINGS);
    if (QGSettings::isSchemaInstalled(id_panelposition)) {
        QGSettings *m_postionGSettings = new QGSettings(id_panelposition);
        connect(m_postionGSettings, &QGSettings::changed, this, [=] (const QString &key) {
            if (key==PANEL_POSITION_KEY) {
                setMaskPostion();
            }
        });
    }
}

/************************************************

 ************************************************/
UKUITaskBar::~UKUITaskBar()
{
    for (auto it = m_vQuickLaunchBtn.begin(); it != m_vQuickLaunchBtn.end();) {
        (*it)->deleteLater();
        m_vQuickLaunchBtn.erase(it);
    }
    m_vQuickLaunchBtn.clear();
}

void UKUITaskBar::initMaskUI()
{
    //支持黑白两套主题
    m_maskImg->load("/usr/share/ukui-panel/panel/img/leftMask.svg");
    QColor color = QApplication::palette().color(QPalette::Window);
    color.setAlpha(255);
    for (int x = 0; x <= m_maskImg->width(); x++) {
        color.setAlpha(color.alpha() - 255/m_maskImg->width());
        for (int y = 0; y < m_maskImg->height(); y++) {
            if (color.alpha() > 0) {
                m_maskImg->setPixelColor(x, y, color);
            }
        }
    }
    //初始化遮罩属性
    m_beginMaskLabel->setScaledContents(true);  //设置缩放
    m_beginMaskLabel->setAttribute(Qt::WA_TransparentForMouseEvents, true); //设置鼠标穿透
    m_beginMaskLabel->raise();                 //设置在最顶层
    m_beginMaskLabel->hide();                 //设置默认隐藏
    m_endMaskLabel->setScaledContents(true);
    m_endMaskLabel->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    m_endMaskLabel->raise();
    m_endMaskLabel->hide();

    setMaskPostion();
}

void UKUITaskBar::setMaskPostion()
{
    if(panel()->isHorizontal()) {
        m_beginMaskLabel->setPixmap(QPixmap::fromImage(*m_maskImg));
        m_beginMaskLabel->setGeometry(0, 0, panel()->panelSize(), panel()->panelSize());

        QImage rightimg = m_maskImg->mirrored(true, false);  //水平镜像
        m_endMaskLabel->setPixmap(QPixmap::fromImage(rightimg));
        m_endMaskLabel->setGeometry(this->width() - m_endMaskLabel->width(), 0,
                                    panel()->panelSize(), panel()->panelSize());
    } else {
        QMatrix upmatrix;
        upmatrix.rotate(90.0);         //顺时针旋转90度
        QImage upimg = m_maskImg->transformed(upmatrix,Qt::FastTransformation);
        m_beginMaskLabel->setPixmap(QPixmap::fromImage(upimg));
        m_beginMaskLabel->setGeometry(0, 0, panel()->panelSize(), panel()->panelSize());

        QMatrix bottommatrix;
        bottommatrix.rotate(-90.0);    //逆时针旋转90度
        QImage bottomimg = m_maskImg->transformed(bottommatrix,Qt::FastTransformation);
        m_endMaskLabel->setPixmap(QPixmap::fromImage(bottomimg));
        m_endMaskLabel->setGeometry(0, this->height() - m_endMaskLabel->height(),
                                    panel()->panelSize(), panel()->panelSize());
    }

}

QString UKUITaskBar::readFile(const QString &filename)
{
    QFile f(filename);
    if (!f.open(QFile::ReadOnly)) {
        return QString();
    } else {
        QTextStream in(&f);
        return in.readAll();
    }
}

void UKUITaskBar::onDesktopChanged()
{
    for (auto i = m_knownWindows.begin(); m_knownWindows.end() != i; ++i) {
        (*i)->onDesktopChanged();
        if ((*i)->m_existSameQckBtn) {
            UKUITaskGroup* btn = (*i)->getOwnQckBtn();
            if (m_vQuickLaunchBtn.contains(btn))
                btn->setVisible((*i)->isHidden());
        }
    }
}

void UKUITaskBar::readPanelConfig(bool isTabletMode)
{
    if (!isTabletMode) {
        refreshQuickLaunch();
    }
}

void UKUITaskBar::refreshQuickLaunch()
{
    for (auto it = m_vQuickLaunchBtn.begin(); it != m_vQuickLaunchBtn.end();) {
        (*it)->deleteLater();
        m_vQuickLaunchBtn.erase(it);
    }

    QString desktop;
    QString file;

    //gsetting的方式读取写入 apps
    QList<QMap<QString, QVariant> > apps = m_plugin->settings()->readArray("apps");
    QString filename = QDir::homePath() + "/.config/ukui/panel.conf";
    QSettings user_qsettings(filename,QSettings::IniFormat);
    QStringList groupname = user_qsettings.childGroups();
    //为了兼容3.0版本和3.1版本，后续版本考虑删除
    if (apps.isEmpty() && groupname.contains("quicklaunch")) {
        apps = copyQuicklaunchConfig();
    } else if (groupname.contains("quicklaunch")) {
            user_qsettings.remove("quicklaunch");
    }
    addButtonForQuicklanch(apps);
}

QList<QMap<QString, QVariant> > UKUITaskBar::copyQuicklaunchConfig()
{
    QString filename = QDir::homePath() + "/.config/ukui/panel.conf";
    //若taskbar中没有apps，则把quicklaunch中的内容复制到taskbar
    qDebug()<<"Taskbar is empty, read apps from quicklaunch";
    QSettings user_qsettings(filename,QSettings::IniFormat);
    user_qsettings.beginGroup("quicklaunch");
    QList<QMap<QString, QVariant> > array;
    int size = user_qsettings.beginReadArray("apps");
    for (int i = 0; i < size; ++i) {
        user_qsettings.setArrayIndex(i);
        QMap<QString, QVariant> map;
        map["desktop"] = user_qsettings.value("desktop");
        if (array.contains(map)) {
            continue;
        } else {
            array << map;
        }
    }
    user_qsettings.endArray();
    user_qsettings.endGroup();
    user_qsettings.remove("quicklaunch");
    user_qsettings.sync();
    return array;
}

void UKUITaskBar::addButtonForQuicklanch(QList<QMap<QString, QVariant> > apps)
{
    for (auto it = m_vQuickLaunchBtn.begin(); it != m_vQuickLaunchBtn.end();) {
        UKUITaskGroup * quicklaunch = m_vQuickLaunchBtn.value(m_vQuickLaunchBtn.indexOf(*it));
        if(quicklaunch->m_existSameQckBtn == true) {
            it++;
            continue;
        }
        (*it)->deleteLater();
        m_vQuickLaunchBtn.erase(it);
    }

    for (const QMap<QString, QVariant> &app : apps) {
        QString desktop = app.value("desktop", "").toString();
        qDebug()<<"desktop  ******"<<desktop;

        if (!desktop.isEmpty()) {
            XdgDesktopFile xdg;
            if (xdg.load(desktop)) {
                if (!checkButton(new QuickLaunchAction(&xdg, this))) {
                    addButton(new QuickLaunchAction(&xdg, this));
                }
            }
        } else {
            qDebug()<<"error desktop file";
        }
    }
}

void UKUITaskBar::securityControlApps(QString mode)
{
    if (mode == "blacklist") {
        QDBusReply<QStringList> list = m_interface->call("get_application_control_list");
        m_controlAppList = list;
        removeBlackListApp();
    } else if (mode == "whitelist") {
        QDBusReply<QStringList> list = m_interface->call("get_application_control_list");
        m_controlAppList = list;
        addWhiteListApp();
    } else {
        refreshQuickLaunch();
    }
}

void UKUITaskBar::removeBlackListApp()
{
    QList<QMap<QString, QVariant>> blacklistAppnames;
    QStringList mblacklist = m_controlAppList;

    for (int i = 0; i < mblacklist.size(); i++) {
        QMap<QString, QVariant> map;
        map["desktop"] = mblacklist.at(i);
        blacklistAppnames << map;
    }
    QList<QMap<QString, QVariant> > normalapps = m_plugin->settings()->readArray("apps");
    for (const QMap<QString, QVariant> &blacklistAppname : blacklistAppnames) {
        if (normalapps.contains(blacklistAppname)) {
            qDebug()<<"normalapps need remove this:"<<blacklistAppname.value("desktop");
            normalapps.removeOne(blacklistAppname);
        }
    }
    addButtonForQuicklanch(normalapps);
}

void UKUITaskBar::addWhiteListApp()
{
    QList<QMap<QString, QVariant>> whitelistAppnames;
    QStringList mwhitelist = m_controlAppList;

    for (int i = 0; i < mwhitelist.size(); i++) {
        QMap<QString, QVariant> map;
        map["desktop"] = mwhitelist.at(i);
        whitelistAppnames << map;
    }
    addButtonForQuicklanch(whitelistAppnames);
}


bool UKUITaskBar::acceptWindow(WId window) const
{
    QFlags<NET::WindowTypeMask> ignoreList;
    ignoreList |= NET::DesktopMask;
    ignoreList |= NET::DockMask;
    ignoreList |= NET::SplashMask;
    ignoreList |= NET::ToolbarMask;
    ignoreList |= NET::MenuMask;
    ignoreList |= NET::PopupMenuMask;
    ignoreList |= NET::NotificationMask;

    KWindowInfo info(window, NET::WMWindowType | NET::WMState, NET::WM2TransientFor);
    if (!info.valid()) {
        return false;
    }

    if (NET::typeMatchesMask(info.windowType(NET::AllTypesMask), ignoreList)) {
        return false;
    }

    if (info.state() & NET::SkipTaskbar) {
        return false;
    }

    // WM_TRANSIENT_FOR hint not set - normal window
    WId transFor = info.transientFor();
    if (transFor == 0 || transFor == window || transFor == (WId) QX11Info::appRootWindow()) {
        return true;
    }

    info = KWindowInfo(transFor, NET::WMWindowType);

    QFlags<NET::WindowTypeMask> normalFlag;
    normalFlag |= NET::NormalMask;
    normalFlag |= NET::DialogMask;
    normalFlag |= NET::UtilityMask;

    return !NET::typeMatchesMask(info.windowType(NET::AllTypesMask), normalFlag);
}

QString UKUITaskBar::isComputerOrTrash(QString urlName) {
    if (!urlName.compare("computer:///"))
        return QString("/usr/share/applications/peony-computer.desktop");
    if (!urlName.compare("trash:///"))
        return QString("/usr/share/applications/peony-trash.desktop");
    return urlName;
}

bool UKUITaskBar::isQuickLaunchBtn(QString desktopName)
{
    for(int i=0; i<m_vQuickLaunchBtn.size(); i++) {
        QString btnDesktopPath = m_vQuickLaunchBtn.at(i)->m_fileName;
        QString btnDesktopName = btnDesktopPath.section('/', -1, -1);
        if (btnDesktopName.isEmpty())
            return false;
        if (btnDesktopName.compare(desktopName) == 0)
            return true;
    }
    return false;
}

bool UKUITaskBar::isKnownWindows(QString desktopName)
{
    QMap<WId, UKUITaskGroup*>::iterator iter = m_knownWindows.begin();
    for(iter; iter!=m_knownWindows.end(); iter++) {
        QString btnDesktopPath = iter.value()->m_fileName;
        QString btnDesktopName = btnDesktopPath.section('/', -1, -1);
        if (btnDesktopName.isEmpty())
            return false;
        if (btnDesktopName.compare(desktopName) == 0)
            return true;
    }
    return false;
}

QString UKUITaskBar::getKnownWindowsDesktopPath(QString desktopName)
{
    QMap<WId, UKUITaskGroup*>::iterator iter = m_knownWindows.begin();
    for(iter; iter!=m_knownWindows.end(); iter++) {
        QString btnDesktopPath = iter.value()->m_fileName;
        QString btnDesktopName = btnDesktopPath.section('/', -1, -1);
        if (btnDesktopName.isEmpty())
            return QString();
        if (btnDesktopName.compare(desktopName) == 0)
            return btnDesktopPath;
    }
    return QString();
}

bool UKUITaskBar::checkIfExist(QString arg)
{
    if(countOfButtons() > 0)
    {
        const auto url = QUrl(arg);
        QString fileName(url.isLocalFile() ? url.toLocalFile() : url.url());
        XdgDesktopFile xdg;
        xdg.load(fileName);
        bool ifExist;
        ifExist = checkButton(new QuickLaunchAction(&xdg, this));
        return ifExist;
    }
    return 0;
}

void UKUITaskBar::dropEvent(QDropEvent *e)
{
    const QSet<QUrl> dragDesktopUrls = e->mimeData()->urls().toSet();
    //支持拖拽多个图标。对链表遍历，逐个处理
    for (const QUrl &url : dragDesktopUrls) {
        bool isHandle = false;
        //解析dragDesktopUrl 获取 Desktop文件名
        QString dragDesktopPath(url.isLocalFile() ? url.toLocalFile() : url.url());
        QString dragDesktopName = dragDesktopPath.section('/', -1, -1);

        // A- 按钮已固定，不作处理
        QString btnDesktopPath;
        QString btnDesktopName;
        for(int i=0; i<m_vQuickLaunchBtn.size(); i++) {
            //解析desktop名
            btnDesktopPath = m_vQuickLaunchBtn.at(i)->m_fileName;
            btnDesktopName = btnDesktopPath.section('/', -1, -1);
            if(btnDesktopName == dragDesktopName) {
                isHandle = true;
                break;
            }
        }
        // B- 按钮已打开，未固定，做固定按钮操作
        if(isHandle == false) {
            QMap<WId, UKUITaskGroup*>::iterator iter = m_knownWindows.begin();
            for(iter; iter!=m_knownWindows.end(); iter++) {
                btnDesktopPath = iter.value()->m_fileName;
                btnDesktopName = btnDesktopPath.section('/', -1, -1);
                if(btnDesktopName == dragDesktopName) {
                    addToTaskbar(iter.value()->m_fileName);
                    realign();
                    isHandle = true;
                    break;
                }
            }
        }
        // C- taskbar中没有该按钮， 创建新按钮，固定按钮
        if(isHandle == false) {
            addToTaskbar(dragDesktopPath);
        }
    }
    saveSettings();
}

void UKUITaskBar::dragEnterEvent(QDragEnterEvent* event)
{
    const auto urls = event->mimeData()->urls().toSet();
    for (const QUrl &url : urls)
    {
        QString urlName(url.isLocalFile() ? url.toLocalFile() : url.url());
        QString fileName("/usr/share/applications/");

        fileName.append(urlName.section('/', -1, -1));
        fileName = isComputerOrTrash(urlName);
        urlName = isComputerOrTrash(urlName);
        if (checkIfExist(urlName)) return;
        if (checkIfExist(fileName)) return;
        if (!isDesktopFile(urlName)) return;

    }

    if (event->mimeData()->hasFormat(UKUITaskGroup::mimeDataFormat()))
    {
        event->acceptProposedAction();
        buttonMove(nullptr, qobject_cast<UKUITaskGroup *>(event->source()), event->pos());
    } else
        event->ignore();
    if (event->mimeData()->hasUrls())
    {
        event->acceptProposedAction();
        return;
    }

    if (event->source() && event->source()->parent() == this)
    {
        event->acceptProposedAction();
    }
    QWidget::dragEnterEvent(event);
}

/************************************************

 ************************************************/
void UKUITaskBar::dragMoveEvent(QDragMoveEvent * event)
{
    //we don't get any dragMoveEvents if dragEnter wasn't accepted

    buttonMove(nullptr, qobject_cast<UKUITaskGroup *>(event->source()), event->pos());
    QWidget::dragMoveEvent(event);
}

bool UKUITaskBar::isDesktopFile(QString urlName) {
   return urlName.section('/', -1, -1).section('.', -1, -1) == QString("desktop");
}

void UKUITaskBar::buttonMove(UKUITaskGroup * dst, UKUITaskGroup * src, QPoint const & pos)
{
    int src_index;
    if (!src || -1 == (src_index = m_layout->indexOf(src))) {
        return;
    }

    const int size = m_layout->count();
    Q_ASSERT(0 < size);
    //dst is nullptr in case the drop occured on empty space in taskbar
    int dst_index;
    if (nullptr == dst) {
        //moving based on taskbar (not signaled by button)
        QRect occupied = m_layout->occupiedGeometry();
        QRect last_empty_row{occupied};
        const QRect last_item_geometry = m_layout->itemAt(size - 1)->geometry();
        if (m_plugin->panel()->isHorizontal()) {
            if (isRightToLeft()) {
                last_empty_row.setTopRight(last_item_geometry.topLeft());
            } else {
                last_empty_row.setTopLeft(last_item_geometry.topRight());
            }
        } else {
            if (isRightToLeft()) {
                last_empty_row.setTopRight(last_item_geometry.topRight());
            } else {
                last_empty_row.setTopLeft(last_item_geometry.topLeft());
            }
        }
        if (occupied.contains(pos) && !last_empty_row.contains(pos)) {
            return;
        }

        dst_index = size;
    } else {
        //moving based on signal from child button
        dst_index = m_layout->indexOf(dst);
    }

    //moving lower index to higher one => consider as the QList::move => insert(to, takeAt(from))
    if (src_index < dst_index) {
        if (size == dst_index || src_index + 1 != dst_index) {
            --dst_index;
        } else {
            //switching positions of next standing
            const int tmp_index = src_index;
            src_index = dst_index;
            dst_index = tmp_index;
        }
    }

    if (dst_index == src_index || m_layout->animatedMoveInProgress()) {
        return;
    }

    m_layout->moveItem(src_index, dst_index, true);
}

void UKUITaskBar::groupBecomeEmptySlot()
{
    //group now contains no buttons - clean up in hash and delete the group
    UKUITaskGroup * const group = qobject_cast<UKUITaskGroup*>(sender());
    Q_ASSERT(group);

    for (auto i = m_knownWindows.begin(); m_knownWindows.end() != i; ) {
        if (group == *i) {
            m_swid.removeOne(i.key());
            i = m_knownWindows.erase(i);
            break;
        } else {
            ++i;
        }
    }
    for (auto it = m_vQuickLaunchBtn.begin(); it!=m_vQuickLaunchBtn.end(); ++it) {
        UKUITaskGroup *pQuickBtn = *it;
        if(pQuickBtn->m_desktopName == group->m_desktopName
           &&(m_layout->indexOf(pQuickBtn) >= 0 )) {
            pQuickBtn->setHidden(false);
            m_layout->moveItem(m_layout->indexOf(pQuickBtn), m_layout->indexOf(group));
            pQuickBtn->m_existSameQckBtn = false;
            break;
        }
    }
    m_layout->removeWidget(group);
    group->deleteLater();
}

void UKUITaskBar::addWindow(WId window)
{
    // If grouping disabled group behaves like regular button
    const QString group_id = m_groupingEnabled ? KWindowInfo(window, 0, NET::WM2WindowClass).windowClassClass() : QString("%1").arg(window);
    if (m_ignoreWindow.contains(group_id)) {
        return;
    }

    UKUITaskGroup *group = nullptr;
    bool isNeedAddNewWidget = true;
    auto i_group = m_knownWindows.find(window);
    if (m_knownWindows.end() != i_group) {
        if ((*i_group)->groupName() == group_id) {
            group = *i_group;
        } else {
            (*i_group)->onWindowRemoved(window);
        }
    }
    /*check if window belongs to some existing group
     * 安卓兼容应用的组名为kydroid-display-window
     * 需要将安卓兼容目录的分组特性关闭
    */

    QStringList andriod_window_list;
    andriod_window_list<<"kydroid-display-window"<<"kylin-kmre-window"<<"";
    if (!group && m_groupingEnabled && !andriod_window_list.contains(group_id)) {
        for (auto i = m_knownWindows.cbegin(), i_e = m_knownWindows.cend(); i != i_e; ++i) {
            if ((*i)->groupName() == group_id) {
                group = *i;
                break;
            }
        }
    }

    if (!group) {
        group = new UKUITaskGroup(group_id, window, this);
        connect(group, SIGNAL(groupBecomeEmpty(QString)), this, SLOT(groupBecomeEmptySlot()));
        connect(group, SIGNAL(t_saveSettings()), this, SLOT(saveSettingsSlot()));
        connect(group, SIGNAL(WindowAddtoTaskBar(QString)), this, SLOT(WindowAddtoTaskBar(QString)));
        connect(group, SIGNAL(WindowRemovefromTaskBar(QString)), this, SLOT(WindowRemovefromTaskBar(QString)));
        connect(group, SIGNAL(visibilityChanged(bool)), this, SLOT(refreshPlaceholderVisibility()));
        connect(group, &UKUITaskGroup::popupShown, this, &UKUITaskBar::popupShown);
        connect(group, &UKUITaskButton::dragging, this, [this] (QObject * dragSource, QPoint const & pos) {
                switchButtons(qobject_cast<UKUITaskGroup *>(sender()), qobject_cast<UKUITaskGroup *>(dragSource));//, pos);
                });
        for (auto it = m_vQuickLaunchBtn.begin(); it!=m_vQuickLaunchBtn.end(); ++it) {
            UKUITaskGroup *pQuickBtn = *it;
            if(pQuickBtn->m_desktopName == group->m_desktopName
               &&(m_layout->indexOf(pQuickBtn) >= 0 )) {
                m_layout->addWidget(group);
                m_layout->moveItem(m_layout->indexOf(group), m_layout->indexOf(pQuickBtn));
                pQuickBtn->setHidden(true);
                isNeedAddNewWidget = false;
                group->m_existSameQckBtn = true;
                pQuickBtn->m_existSameQckBtn = true;
                group->setQckLchBtn(pQuickBtn);
                break;
            }
        }
        if(isNeedAddNewWidget) {
            m_layout->addWidget(group);
        }
        group->setToolButtonsStyle(m_buttonStyle);
    }
    m_knownWindows[window] = group;
    m_swid.push_back(window);

    group->addWindow(window);
    group->groupName();
    group->updateIcon();
}

auto UKUITaskBar::removeWindow(windowMap_t::iterator pos) -> windowMap_t::iterator
{
    WId const window = pos.key();
    UKUITaskGroup * const group = *pos;
    m_swid.removeOne(window);
    auto ret = m_knownWindows.erase(pos);
    group->onWindowRemoved(window);
    //if (countOfButtons() <= 32) m_tmpWidget->setHidden(true);
    return ret;
}

void UKUITaskBar::refreshTaskList()
{
    QList<WId> new_list;
    // Just add new windows to groups, deleting is up to the groups
    const auto wnds = KWindowSystem::stackingOrder();
    for (auto const wnd: wnds) {
        if (acceptWindow(wnd)) {
            new_list << wnd;
            addWindow(wnd);
        }
    }
  //  m_layout->addWidget(m_tmpWidget);

    //emulate windowRemoved if known window not reported by KWindowSystem
    for (auto i = m_knownWindows.begin(), i_e = m_knownWindows.end(); i != i_e; ) {
        if (0 > new_list.indexOf(i.key())) {
            i = removeWindow(i);
        } else {
            ++i;
        }
    }

    refreshPlaceholderVisibility();
}


void UKUITaskBar::onWindowChanged(WId window, NET::Properties prop, NET::Properties2 prop2)
{
    auto i = m_knownWindows.find(window);
    if (m_knownWindows.end() != i) {
        if (!(*i)->onWindowChanged(window, prop, prop2) && acceptWindow(window)) {
            // window is removed from a group because of class change, so we should add it again
            addWindow(window);
        }
    }
}

void UKUITaskBar::onWindowAdded(WId window)
{
    qDebug()<<"window    is :  ******"<<window;
    auto const pos = m_knownWindows.find(window);
    if (m_knownWindows.end() == pos && acceptWindow(window)) {
        addWindow(window);
    }
}

void UKUITaskBar::onWindowRemoved(WId window)
{
    auto const pos = m_knownWindows.find(window);
    if (m_knownWindows.end() != pos) {
        removeWindow(pos);
    }
}

void UKUITaskBar::refreshButtonRotation()
{
    bool autoRotate = m_autoRotate && (m_buttonStyle != Qt::ToolButtonIconOnly);

    IUKUIPanel::Position panelPosition = m_plugin->panel()->position();
   // emit buttonRotationRefreshed(autoRotate, panelPosition);
}

/************************************************

 ************************************************/
void UKUITaskBar::refreshPlaceholderVisibility()
{
    bool haveVisibleWindow = false;
    for (auto i = m_knownWindows.cbegin(), i_e = m_knownWindows.cend(); i_e != i; ++i) {
        if ((*i)->isVisible()) {
            haveVisibleWindow = true;
            break;
        }
    }
    m_placeHolder->setVisible(!haveVisibleWindow);
    if (haveVisibleWindow || m_layout->count() != 0) {
        m_placeHolder->setFixedSize(0,0);
     } else {
        m_placeHolder->setMinimumSize(1,1);
        m_placeHolder->setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
    }
}

/************************************************

 ************************************************/
void UKUITaskBar::setButtonStyle(Qt::ToolButtonStyle buttonStyle)
{
    emit buttonStyleRefreshed(m_buttonStyle);
}

void UKUITaskBar::settingsChanged()
{
    bool groupingEnabledOld = m_groupingEnabled;

    m_buttonWidth = m_plugin->settings()->value("buttonWidth", 400).toInt();
    m_buttonHeight = m_plugin->settings()->value("buttonHeight", 100).toInt();
    QString s = m_plugin->settings()->value("buttonStyle").toString().toUpper();

    if (s == "ICON") {
        setButtonStyle(Qt::ToolButtonIconOnly);
    } else if (s == "TEXT") {
        setButtonStyle(Qt::ToolButtonTextOnly);
    } else {
        setButtonStyle(Qt::ToolButtonIconOnly);
    }

    m_showDesktopNum = m_plugin->settings()->value("showDesktopNum", m_showDesktopNum).toInt();
    m_autoRotate = m_plugin->settings()->value("autoRotate", true).toBool();
    m_groupingEnabled = m_plugin->settings()->value("groupingEnabled",true).toBool();

    // Delete all groups if grouping feature toggled and start over
    if (groupingEnabledOld != m_groupingEnabled) {
        for (int i = m_knownWindows.size() - 1; 0 <= i; --i) {
            UKUITaskGroup * group = m_knownWindows.value(m_swid.value(i));
            if (nullptr != group) {
                m_layout->takeAt(i);
                group->deleteLater();
            }
        }
        m_knownWindows.clear();
        m_swid.clear();
    }

    refreshTaskList();
}

void UKUITaskBar::realign()
{
    refreshButtonRotation();

    IUKUIPanel *panel = m_plugin->panel();
    QSize btnSize = QSize(m_plugin->panel()->panelSize(), m_plugin->panel()->panelSize());
    int iconsize = panel->iconSize();

    bool rotated = false;
    if (panel->isHorizontal()) {
        this->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        this->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        this->setMinimumHeight(panel->panelSize());
        m_allFrame->setMinimumSize(QSize((m_layout->count())*panel->panelSize(),panel->panelSize()));
        if (m_allFrame->width() < this->width()) {
            m_allFrame->setFixedWidth(this->width());
        }

        m_layout->setRowCount(panel->lineCount());
        m_layout->setColumnCount(0);

        m_beginMaskLabel->setGeometry(0, 0, panel->panelSize(), panel->panelSize());
        m_endMaskLabel->setGeometry(this->width() - m_endMaskLabel->width(), 0,
                                      panel->panelSize(), panel->panelSize());
        if(m_layout->count() * panel->panelSize() > this->width()) {
            m_endMaskLabel->show();
        } else {
            m_beginMaskLabel->hide();
            m_endMaskLabel->hide();
        }
    } else {
        this->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        this->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        this->setMinimumWidth(panel->panelSize());
        m_allFrame->setMinimumSize(QSize(panel->panelSize(),(m_layout->count())*panel->panelSize()));
        if (m_allFrame->height() < this->height()) {
            m_allFrame->setFixedHeight(this->height());
        }

        m_layout->setRowCount(0);

        if (m_buttonStyle == Qt::ToolButtonIconOnly) {
            // Vertical + Icons
            m_layout->setColumnCount(panel->lineCount());
        } else {
            rotated = m_autoRotate && (panel->position() == IUKUIPanel::PositionLeft || panel->position() == IUKUIPanel::PositionRight);

            // Vertical + Text
            if (rotated) {
                m_layout->setColumnCount(panel->lineCount());
            } else {
                m_layout->setColumnCount(1);
            }
        }
        m_beginMaskLabel->setGeometry(0, 0, panel->panelSize(), panel->panelSize());
        m_endMaskLabel->setGeometry(0, this->height() - m_endMaskLabel->height(),
                                       panel->panelSize(), panel->panelSize());
        if(m_layout->count() * panel->panelSize() > this->height()) {
            m_endMaskLabel->show();
        } else {
            m_beginMaskLabel->hide();
            m_endMaskLabel->hide();
        }
    }

    for(auto it= m_knownWindows.begin(); it != m_knownWindows.end();it++) {
        UKUITaskGroup *group = it.value();
        group->setIconSize(QSize(iconsize,iconsize));
    }
    for (int i = 0; i < m_vQuickLaunchBtn.size(); i++) {
        UKUITaskGroup * quicklaunch = m_vQuickLaunchBtn.value(i);
        quicklaunch->setIconSize(QSize(iconsize, iconsize));
    }
    m_layout->setCellFixedSize(btnSize);
    //our placement on screen could have been changed
    emit showOnlySettingChanged();
    emit refreshIconGeometry();

    if (panel->isHorizontal()) {
        horizontalScrollBar()->setMaximum(m_allFrame->width() - this->width());
    } else {
        verticalScrollBar()->setMaximum(m_allFrame->height() - this->height());
    }
}

void UKUITaskBar::wheelEvent(QWheelEvent* event)
{
    if (this->verticalScrollBarPolicy()==Qt::ScrollBarAlwaysOff) {
        if (event->delta()>=0) {
            horizontalScrollBar()->setValue(horizontalScrollBar()->value()-40);
        } else {
            horizontalScrollBar()->setValue(horizontalScrollBar()->value()+40);
            if (horizontalScrollBar()->value()>m_allFrame->width()) {
                horizontalScrollBar()->setValue(m_allFrame->width());
            }
        }

        if(horizontalScrollBar()->value() != 0) {
            m_beginMaskLabel->show();
        } else {
            m_beginMaskLabel->hide();
        }
        if (horizontalScrollBar()->value() == horizontalScrollBar()->maximum()) {
            m_endMaskLabel->hide();
        } else {
            m_endMaskLabel->show();
        }
    } else {
        if (event->delta()>=0) {
            verticalScrollBar()->setValue(verticalScrollBar()->value()-40);
        } else {
            verticalScrollBar()->setValue(verticalScrollBar()->value()+40);
        }
        if(verticalScrollBar()->value() != 0) {
            m_beginMaskLabel->show();
        } else {
            m_beginMaskLabel->hide();
        }
        if (verticalScrollBar()->value() == verticalScrollBar()->maximum()) {
            m_endMaskLabel->hide();
        } else {
            m_endMaskLabel->show();
        }
    }
}

void UKUITaskBar::resizeEvent(QResizeEvent* event)
{
    emit refreshIconGeometry();
    return QWidget::resizeEvent(event);
}

void UKUITaskBar::changeEvent(QEvent* event)
{
    // if current style is changed, reset the base style of the proxy style
    // so we can apply the new style correctly to task buttons.
    if(event->type() == QEvent::StyleChange)
        m_style->setBaseStyle(NULL);

    QFrame::changeEvent(event);
}

void UKUITaskBar::enterEvent(QEvent *)
{
    update();
}

void UKUITaskBar::leaveEvent(QEvent *)
{
    update();
}

void UKUITaskBar::mouseMoveEvent(QMouseEvent *e)
{
    QFrame::mouseMoveEvent(e);
}


void UKUITaskBar::mousePressEvent(QMouseEvent *)
{
    QDBusMessage message =QDBusMessage::createSignal("/taskbar/click", "com.ukui.panel.plugins.taskbar", "sendToUkuiDEApp");
    QDBusConnection::sessionBus().send(message);
}

/// About Quick Launch Functions

void UKUITaskBar::addButton(QuickLaunchAction* action)
{
    bool isNeedAddNewWidget = true;
    UKUITaskGroup *btn = new UKUITaskGroup(action, m_plugin, this);
    btn->setArrowType(Qt::NoArrow);
    /*＠bug
     * 快速启动栏右键菜单原本的样式有对于不可选项有置灰效果，
     * 后跟随主题框架之后置灰效果消失，可能与此属性相关
     */
    for (auto it = m_knownWindows.begin(); it!=m_knownWindows.end(); ++it) {
        UKUITaskGroup *group = *it;
        if(btn->m_desktopName == group->m_desktopName
           &&(m_layout->indexOf(group) >= 0)) {
            m_layout->addWidget(btn);
            m_layout->moveItem(m_layout->indexOf(btn), m_layout->indexOf(group));
            isNeedAddNewWidget = false;
            group->m_existSameQckBtn = true;
            btn->m_existSameQckBtn = true;
            m_vQuickLaunchBtn.push_back(btn);
            group->setQckLchBtn(btn);
            btn->setHidden(group->isVisible());
            break;
        }
    }
    if (isNeedAddNewWidget) {
        m_layout->addWidget(btn);
        btn->setIconSize(QSize(m_plugin->panel()->iconSize(),m_plugin->panel()->iconSize()));
        m_vQuickLaunchBtn.push_back(btn);
        m_layout->moveItem(m_layout->indexOf(btn), countOfButtons() - 1);
    }
    connect(btn, &UKUITaskButton::dragging, this, [this] (QObject * dragSource, QPoint const & pos) {
            switchButtons(qobject_cast<UKUITaskGroup *>(sender()), qobject_cast<UKUITaskGroup *>(dragSource));//, pos);
            });
    connect(btn, SIGNAL(buttonDeleted()), this, SLOT(buttonDeleted()));
    connect(btn, SIGNAL(t_saveSettings()), this, SLOT(saveSettingsSlot()));
}

void UKUITaskBar::switchButtons(UKUITaskGroup *dst_button, UKUITaskGroup *src_button)
{
    if (dst_button == src_button) {
        return;
    }
    if (!dst_button || !src_button) {
        return;
    }

    int dst = m_layout->indexOf(dst_button);
    int src = m_layout->indexOf(src_button);
    if (dst == src || m_layout->animatedMoveInProgress()) {
        return;
    }
    m_layout->moveItem(src, dst, true);
    saveSettings();
}

bool UKUITaskBar::checkButton(QuickLaunchAction* action)
{
    bool checkresult;
    UKUITaskGroup* btn = new UKUITaskGroup(action, m_plugin, this);
    int i = 0;
    int counts = m_vQuickLaunchBtn.size();
    if (m_vQuickLaunchBtn.size()>0) {
        while (i != counts) {
            UKUITaskGroup *b = m_vQuickLaunchBtn.value(i);
            qDebug()<<"m_layout->itemAt("<<i<<") ";
            if(b->m_desktopName == btn->m_desktopName) {
                checkresult=true;
                break;
            } else {
                checkresult=false;
                ++i;
            }
        }
        delete btn;
        return checkresult;
    } else {
        qDebug()<<"countOfButtons =  "<<countOfButtons();
        delete btn;
        return false;
    }
}

/* 以xdg的方式删除　button*/
void UKUITaskBar::removeButton(QuickLaunchAction* action)
{
    int i = 0;
    UKUITaskGroup* btn = new UKUITaskGroup(action, m_plugin, this);
    if (!btn) {
        return;
    }
    while (i < m_vQuickLaunchBtn.size()) {
        UKUITaskGroup *tmp = m_vQuickLaunchBtn.value(i);
        if (QString::compare(btn->m_desktopName, tmp->m_desktopName) == 0) {
            doInitGroupButton(tmp->m_desktopName);
            tmp->deleteLater();
            m_layout->removeWidget(tmp);
            m_vQuickLaunchBtn.remove(i);
            break;
        }
        ++i;
    }

    btn->deleteLater();
    saveSettings();
}

void UKUITaskBar::removeButton(QString file)
{
    int i = 0;
    while (i < m_vQuickLaunchBtn.size()) {
        UKUITaskGroup *tmp = m_vQuickLaunchBtn.value(i);
        if (QString::compare(file, tmp->m_desktopName) == 0) {
            doInitGroupButton(tmp->m_desktopName);
            tmp->deleteLater();
            m_layout->removeWidget(tmp);
            m_vQuickLaunchBtn.remove(i);
            break;
        }
        ++i;
    }
}

void UKUITaskBar::WindowAddtoTaskBar(QString arg)
{
    for(auto it= m_knownWindows.begin(); it != m_knownWindows.end();it++) {
        UKUITaskGroup *group = it.value();
            if (arg.compare(group->groupName()) == 0) {
                addToTaskbar(group->m_fileName);
                realign();
                break;
        }
    }
}

void UKUITaskBar::WindowRemovefromTaskBar(QString arg)
{
    for (auto it = m_vQuickLaunchBtn.begin(); it!=m_vQuickLaunchBtn.end(); ++it) {
        UKUITaskGroup *pQuickBtn = *it;
        if(pQuickBtn->m_desktopName == arg && (m_layout->indexOf(pQuickBtn) >= 0 )) {
            doInitGroupButton(pQuickBtn->m_desktopName);
            m_vQuickLaunchBtn.removeOne(pQuickBtn);
            pQuickBtn->deleteLater();
            m_layout->removeWidget(pQuickBtn);
            saveSettings();
            break;
        }
    }
}

// 只要任何监控的目录更新（添加、删除、重命名），就会调用。
void UKUITaskBar::directoryUpdated(const QString &path)
{
    // 比较最新的内容和保存的内容找出区别(变化)
    QStringList currentrylist = m_currentContentsMap[path];
    const QDir dir(path);
    QStringList newentrylist = dir.entryList(QDir::NoDotAndDotDot  | QDir::AllDirs | QDir::Files, QDir::DirsFirst);
    QSet<QString> newdirset = QSet<QString>::fromList(newentrylist);
    QSet<QString> currentdirset = QSet<QString>::fromList(currentrylist);

    // 文件已被移除
    QSet<QString> deletedfiles = currentdirset - newdirset;
    QStringList deletefile = deletedfiles.toList();

    // 更新当前设置
    m_currentContentsMap[path] = newentrylist;

    // 从Dir中删除文件/目录
    if (!deletefile.isEmpty()) {
        foreach (QString file, deletefile) {
            removeButton(path+file);
        }
    }
}


void UKUITaskBar::addToTaskbar(QString arg)
{
    const auto url=QUrl(arg);
    QString fileName(url.isLocalFile() ? url.toLocalFile() : url.url());
    QFileInfo fi(fileName);
    XdgDesktopFile xdg;
    if (xdg.load(fileName)) {
        if (!checkButton(new QuickLaunchAction(&xdg, this))) {
            addButton(new QuickLaunchAction(&xdg, this));
            m_placeHolder->hide();
        }
    } else {
        qWarning() << "XdgDesktopFile" << fileName << "is not valid";
        QMessageBox::information(this, tr("Drop Error"),
                                 tr("File/URL '%1' cannot be embedded into QuickLaunch for now").arg(fileName)
                                 );
    }
    saveSettings();
    realign();
}

void UKUITaskBar::removeFromTaskbar(QString arg)
{
    XdgDesktopFile xdg;
    xdg.load(arg);
    removeButton(new QuickLaunchAction(&xdg, this));
    realign();
}

void UKUITaskBar::doInitGroupButton(QString sname)
{
    for(auto it= m_knownWindows.begin(); it != m_knownWindows.end();it++) {
        UKUITaskGroup *group = it.value();
        if (group->m_existSameQckBtn) {
            if (sname == group->m_desktopName) {
                    group->m_existSameQckBtn = false;
                    group->setQckLchBtn(NULL);
                    break;
            }
        }
    }
}

void UKUITaskBar::buttonDeleted()
{
    UKUITaskGroup *btn = qobject_cast<UKUITaskGroup*>(sender());
    if (!btn) {
        return;
    }
    for (auto it = m_vQuickLaunchBtn.begin(); it != m_vQuickLaunchBtn.end(); it++) {
        if (*it == btn) {
            for (auto it= m_knownWindows.begin(); it != m_knownWindows.end(); it++) {
                UKUITaskGroup *group = it.value();
                if (group->m_existSameQckBtn) {
                    if (btn->m_desktopName == group->m_desktopName) {
                            group->m_existSameQckBtn = false;
                            group->setQckLchBtn(NULL);
                    }
                }
            }
            m_vQuickLaunchBtn.erase(it);
            break;
        }
    }
    m_layout->removeWidget(btn);
    btn->deleteLater();
    saveSettings();
}

void UKUITaskBar::saveSettingsSlot()
{
    saveSettings();
}

void UKUITaskBar::saveSettings()
{
    PluginSettings *settings = m_plugin->settings();
    settings->remove("apps");
    QList<QMap<QString, QVariant>> hashList;
    int size = m_layout->count();
    for (int j = 0; j < size; ++j) {
        UKUITaskGroup *b = qobject_cast<UKUITaskGroup*>(m_layout->itemAt(j)->widget());
        if (!(m_vQuickLaunchBtn.contains(b) || m_knownWindows.contains(m_knownWindows.key(b)))) {
            continue;
        }
        if (!b->m_statFlag && b->m_existSameQckBtn) {
            continue;
        }
        if (!b) {
            continue;
        }
        if (b->m_statFlag && b->m_existSameQckBtn) {
            b = b->getQckLchBtn();
        }
        if (!b || b->m_statFlag) {
            continue;
        }
        // convert QHash<QString, QString> to QMap<QString, QVariant>
        QMap<QString, QVariant> map;
        QHashIterator<QString, QString> it(b->settingsMap());
        while (it.hasNext()) {
            it.next();
            map[it.key()] = it.value();
        }
        hashList << map;
    }
    settings->setArray("apps", hashList);
}

int UKUITaskBar::countOfButtons() const
{
    return m_layout->count();
}

void UKUITaskBar::wlKwinSigHandler(quint32 wl_winId, int opNo, QString wl_iconName, QString wl_caption)
{
    qDebug()<<"UKUITaskBar::wlKwinSigHandler"<<wl_winId<<opNo<<wl_iconName<<wl_caption;
    if (!opNo) {
//        addWindow_wl(wl_iconName, wl_caption, wl_winId);
    }
    switch (opNo) {
        case 1:
            m_knownWindows.find(wl_winId).value()->setActivateState_wl(false);
            break;
        case 2:
            onWindowRemoved(wl_winId);
            break;
        case 3:
            m_knownWindows.find(wl_winId).value()->setActivateState_wl(true);
            break;
        case 4:
            addWindow_wl(wl_iconName, wl_caption, wl_winId);
            m_knownWindows.find(wl_winId).value()->wl_widgetUpdateTitle(wl_caption);
            break;
    }
}

void UKUITaskBar::addWindow_wl(QString iconName, QString caption, WId window)
{
    const QString group_id = captionExchange(caption);
    if (QIcon::fromTheme(group_id).isNull()) {
        iconName = QDir::homePath() + "/.local/share/icons/" + group_id + ".svg";
        if (!QFile(iconName).exists()) {
            iconName = QDir::homePath() + "/.local/share/icons/" + group_id + ".png";
            if (!QFile(iconName).exists()) {
                iconName = group_id;
            }
        }
    } else {
        iconName = group_id;
    }
    UKUITaskGroup *group = nullptr;
    auto i_group = m_knownWindows.find(window);
    if (m_knownWindows.end() != i_group) {
        if ((*i_group)->groupName() == group_id) {
            group = *i_group;
        } else {
            (*i_group)->onWindowRemoved(window);
        }
    }

    if (!group && m_groupingEnabled && group_id.compare("kylin-video")) {
        for (auto i = m_knownWindows.cbegin(), i_e = m_knownWindows.cend(); i != i_e; ++i) {
            if ((*i)->groupName() == group_id) {
                group = *i;
                break;
            }
        }
    }

    if (!group) {
        group = new UKUITaskGroup(iconName, caption, window, this);
        m_placeHolder->hide();
        connect(group, SIGNAL(groupBecomeEmpty(QString)), this, SLOT(groupBecomeEmptySlot()));
        connect(group, SIGNAL(visibilityChanged(bool)), this, SLOT(refreshPlaceholderVisibility()));
        connect(group, &UKUITaskGroup::popupShown, this, &UKUITaskBar::popupShown);
        connect(group, &UKUITaskButton::dragging, this, [this] (QObject * dragSource, QPoint const & pos) {
                buttonMove(qobject_cast<UKUITaskGroup *>(sender()), qobject_cast<UKUITaskGroup *>(dragSource), pos);
                });

        //wayland临时图标适配主题代码处理
        /*********************************************/
        if (QIcon::fromTheme(group_id).hasThemeIcon(group_id)) {
            group->setIcon(QIcon::fromTheme(group_id));
        } else {
            group->setIcon(QIcon::fromTheme(iconName));
        }

        connect(m_changeTheme, &QGSettings::changed, this, [=] (const QString &key) {
                    if (key=="iconThemeName") {
                        sleep(1);
                        if (QIcon::fromTheme(group_id).hasThemeIcon(group_id)) {
                            group->setIcon(QIcon::fromTheme(group_id));
                        } else {
                            group->setIcon(QIcon::fromTheme(iconName));
                        }
                    }
                });
        QString groupDesktopPath = "/usr/share/applications/" + group_id + ".desktop";
        QString groupDesktopName = groupDesktopPath.section('/', -1, -1);
        bool isNeedAddNewWidget = true;
        for (auto it = m_vQuickLaunchBtn.begin(); it!=m_vQuickLaunchBtn.end(); ++it) {
            UKUITaskGroup *pQuickBtn = *it;
            if(pQuickBtn->m_desktopName == groupDesktopName
               &&(m_layout->indexOf(pQuickBtn) >= 0 )) {
                m_layout->addWidget(group);
                m_layout->moveItem(m_layout->indexOf(group), m_layout->indexOf(pQuickBtn));
                pQuickBtn->setHidden(true);
                isNeedAddNewWidget = false;
                group->m_existSameQckBtn = true;
                pQuickBtn->m_existSameQckBtn = true;
                group->wl_widgetUpdateTitle(caption);
                group->setToolButtonsStyle(m_buttonStyle);
                group->setQckLchBtn(pQuickBtn);
                group->m_fileName = groupDesktopPath;
                group->m_desktopName = groupDesktopName;
                break;
            }
        }

        if (isNeedAddNewWidget) {
            m_layout->addWidget(group);
            group->wl_widgetUpdateTitle(caption);
            group->setToolButtonsStyle(m_buttonStyle);
        }
    }

    m_knownWindows[window] = group;
    group->wl_addWindow(window);
}


QString UKUITaskBar::captionExchange(QString str)
{
    QString temp_group_id=str;
    QStringList strList = temp_group_id.split(" ");
    QString group_id = strList[0];
    QStringList video_list;
    if (m_androidIconHash.keys().contains(temp_group_id)) {
        group_id=m_androidIconHash.value(temp_group_id);
    } else {
        video_list<<"影音"<<"Video";
        if(video_list.contains(group_id)) group_id ="kylin-video";
        else group_id="application-x-desktop";
    }
    return group_id;
}

QHash<QString,QString> UKUITaskBar::matchAndroidIcon()
{
    QHash<QString,QString> hash;
    QFile file("/usr/share/ukui/ukui-panel/plugin-taskbar/name-icon.match");
    if (!file.open(QIODevice::ReadOnly)) {
        qDebug()<<"Read FIle failed";
    }
    while (!file.atEnd()) {
        QString str=file.readLine();
        str.section('picture',1,1).trimmed().toStdString();
        str.simplified();
        QString str_name = str.section(QRegExp("[;]"),0,0);
        str_name = str_name.simplified();
        str_name = str_name.remove("name=");

        QString str_icon = str.section(QRegExp("[;]"),1,1);
        str_icon = str_icon.simplified();
        str_icon = str_icon.remove("icon=");

        hash.insert(str_name,str_icon);
    }

    return hash;
}
