#include "ukuisearch_button.h"
#include <QMenu>
#include <QDebug>
#include <QStyleOption>
#include <QPainter>
#include <QtDBus/QDBusInterface>
#include <QtDBus/QDBusConnection>
#include <QtDBus/QDBusReply>
#include <QFontMetrics>
#include <QFont>
#include <QProcess>

#define MARGIN 8
#define SPACING 4

static inline qreal mixQreal(qreal a, qreal b, qreal bias)
{
    return a + (b - a) * bias;
}


QColor mixColor(const QColor &c1, const QColor &c2, qreal bias)
{
    if (bias <= 0.0) {
        return c1;
    }
    if (bias >= 1.0) {
        return c2;
    }
    if (qIsNaN(bias)) {
        return c1;
    }

    qreal r = mixQreal(c1.redF(),   c2.redF(),   bias);
    qreal g = mixQreal(c1.greenF(), c2.greenF(), bias);
    qreal b = mixQreal(c1.blueF(),  c2.blueF(),  bias);
    qreal a = mixQreal(c1.alphaF(), c2.alphaF(), bias);

    return QColor::fromRgbF(r, g, b, a);
}

SearchButton::SearchButton(QWidget* parent) :
    QToolButton(parent)
{
    const QByteArray panelId(PANEL_SETTINGS);
    if (QGSettings::isSchemaInstalled(panelId)) {
        m_panelGSettings = new QGSettings(panelId);
        if (m_panelGSettings->keys().contains(ICON_SIZE_KEY))
            m_iconSize = m_panelGSettings->get(ICON_SIZE_KEY).toInt();
        if (m_panelGSettings->keys().contains(PANEL_SIZE_KEY))
            m_panelSize = m_panelGSettings->get(PANEL_SIZE_KEY).toInt();
        if  (m_panelGSettings->keys().contains(PANEL_POSITION_KEY))
            m_panelPosition = m_panelGSettings->get(PANEL_POSITION_KEY).toInt();
        connect(m_panelGSettings, &QGSettings::changed, this, [&] (const QString &key){
            if (key == PANEL_SIZE_KEY) {
                m_iconSize = m_panelGSettings->get(ICON_SIZE_KEY).toInt();
                m_panelSize = m_panelGSettings->get(PANEL_SIZE_KEY).toInt();
                updateSize();
            }
            if (key == PANEL_POSITION_KEY) {
                m_panelPosition = m_panelGSettings->get(PANEL_POSITION_KEY).toInt();
                updateStyle();
                updateSize();
            }
        });
    }
    const QByteArray themeId(ORG_UKUI_STYLE);
    if (QGSettings::isSchemaInstalled(themeId)) {
        m_themeGSettings = new QGSettings(themeId);
        connect(m_themeGSettings, &QGSettings::changed, this, [=] (const QString &key) {
            if (key == STYLE_NAME) {
                setNormalColor();
                update();
            }
        });
    }


    m_layout = new QHBoxLayout(this);
    m_layout->setContentsMargins(0, 0, 0, 0);
    m_layout->setSpacing(MARGIN);

    m_icon = new QLabel(this);
    m_icon->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    m_icon->setAttribute(Qt::WA_TranslucentBackground);
    m_icon->setFixedSize(m_iconSize / 2 , m_iconSize / 2);
    m_icon->setPixmap(QIcon::fromTheme("kylin-search", QIcon("/usr/share/ukui-panel/panel/img/ukui-search.svg")).pixmap(m_iconSize / 2, m_iconSize / 2));

    m_text = new QLabel(this);
    m_text->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    m_text->setAttribute(Qt::WA_TranslucentBackground);
    m_text->setText(tr("Search"));

    m_layout->addWidget(m_icon);
    m_layout->addWidget(m_text);
    m_layout->setAlignment(Qt::AlignCenter);

    if (!isHorizontalPanel()) {
        m_text->setVisible(false);
    }
    updateSize();
    updateStyle();
    setNormalColor();
}

SearchButton::~SearchButton()
{
    if (m_panelGSettings) {
        delete m_panelGSettings;
        m_panelGSettings = nullptr;
    }
    if (m_themeGSettings) {
        delete m_themeGSettings;
        m_themeGSettings = nullptr;
    }
    if (m_icon) {
        delete m_icon;
        m_icon = nullptr;
    }
    if (m_text) {
        delete m_text;
        m_text = nullptr;
    }

}

bool SearchButton::isHorizontalPanel()
{
    return m_panelPosition == PanelPosition::Bottom || m_panelPosition == PanelPosition::Top;
}

void SearchButton::mousePressEvent(QMouseEvent *e)
{
    setPressColor();
    update();
    if (Qt::LeftButton == e->button()) {
        QDBusInterface iface("com.ukui.search.service",
                             "/",
                             "org.ukui.search.service",
                             QDBusConnection::sessionBus());
        if (iface.isValid()) {
            iface.call("mainWindowSwitch");
        } else {
            qDebug() << " UKUI Search interface is invalid!";
        }
    }
}

void SearchButton::mouseReleaseEvent(QMouseEvent *e)
{
    setNormalColor();
    update();
}

void SearchButton::contextMenuEvent(QContextMenuEvent *e)
{
    QMenu *rightMenu = new QMenu(this);
    rightMenu->setAttribute(Qt::WA_DeleteOnClose);
    QAction *setting = rightMenu->addAction(QIcon::fromTheme("document-page-setup-symbolic"), tr("Search Settings"));
    connect(setting, &QAction::triggered, [this](){
        openSearchSettings();
    });

    QObject::connect(rightMenu, &QMenu::destroyed, this, [&](){
        this->setAttribute(Qt::WA_UnderMouse, false);
        this->setDown(false);
        this->update();
    });
    rightMenu->setGeometry(caculateMenuPosition(mapToGlobal(e->pos()), rightMenu->sizeHint()));
    rightMenu->show();
}

void SearchButton::paintEvent(QPaintEvent *e)
{
    QStyleOption opt;
    opt.initFrom(this);
    QPainter p(this);

    QColor col= palette().color(QPalette::BrightText);
    col.setAlphaF(0.15);
    p.setPen(col);

    QBrush brush = QBrush(m_backgroundColor);
    p.setBrush(brush);

    p.setRenderHint(QPainter::Antialiasing);
    p.drawRoundedRect(opt.rect, height()/2, height()/2);
    style()->drawPrimitive(QStyle::PE_Widget, &opt, &p, this);
}

void SearchButton::enterEvent(QEvent *e)
{
    setHoverColor();
    update();
}

void SearchButton::leaveEvent(QEvent *e)
{
    setNormalColor();
    update();
}

QRect SearchButton::caculateMenuPosition(const QPoint &absolutePos, const QSize &windowSize)
{
    int x = absolutePos.x(), y = absolutePos.y();
    QRect screen = QApplication::desktop()->screenGeometry(this);

    switch (m_panelPosition)
    {
    case PanelPosition::Top:
        y = m_panelSize;
        break;
    case PanelPosition::Bottom:
        y = screen.height() - m_panelSize - windowSize.height();
        break;
    case PanelPosition::Left:
        x = m_panelSize;
        break;
    case PanelPosition::Right:
        x = screen.width() - m_panelSize - windowSize.width();
        break;
    }

    QRect res(QPoint(x, y), windowSize);
    if (res.right() > screen.right())
        res.moveRight(screen.right());
    if (res.bottom() > screen.bottom())
        res.moveBottom(screen.bottom());
    if (res.left() < screen.left())
        res.moveLeft(screen.left());
    if (res.top() < screen.top())
        res.moveTop(screen.top());

    return res;
}

void SearchButton::setPressColor()
{
    QColor base = this->palette().color(QPalette::Active, QPalette::Base);
    base.setAlphaF(0.95);
    QColor mix = this->palette().color(QPalette::Active, QPalette::BrightText);
    m_backgroundColor = mixColor(base, mix, 0.15);
}

void SearchButton::setHoverColor()
{
    QColor base = this->palette().color(QPalette::Active, QPalette::Base);
    base.setAlphaF(0.95);
    QColor mix = this->palette().color(QPalette::Active, QPalette::BrightText);
    m_backgroundColor = mixColor(base, mix, 0.05);
}

void SearchButton::setNormalColor()
{
    QColor base = this->palette().color(QPalette::Active, QPalette::Base);
    base.setAlphaF(0.95);
    QColor mix = this->palette().color(QPalette::Active, QPalette::BrightText);
    m_backgroundColor = mixColor(base, mix, 0);
}

void SearchButton::updateSize()
{
    m_icon->setFixedSize(m_iconSize / 2 , m_iconSize / 2);
    m_icon->setPixmap(QIcon::fromTheme("", QIcon("/usr/share/ukui-panel/panel/img/ukui-search.svg")).pixmap(m_iconSize / 2, m_iconSize / 2));

    QFont font(QApplication::font());
    QFontMetrics fm(font);
    int width = fm.width(m_text->text()) + m_icon->width() + 3 * MARGIN;
    if (isHorizontalPanel()) {
        setFixedSize(width, m_iconSize);
    } else {
        setFixedSize(m_iconSize, m_iconSize);
    }
}

void SearchButton::updateStyle()
{
    if (isHorizontalPanel()) {
        m_text->setVisible(true);
    } else {
        m_text->setVisible(false);
    }
}

void SearchButton::openSearchSettings()
{
    bool res(false);
    QDBusInterface* appLaunchInterface = new QDBusInterface(QStringLiteral("com.kylin.ProcessManager"),
                                                            QStringLiteral("/com/kylin/ProcessManager/AppLauncher"),
                                                            QStringLiteral("com.kylin.ProcessManager.AppLauncher"),
                                                            QDBusConnection::sessionBus());
    if(!appLaunchInterface->isValid()) {
        qWarning() << qPrintable(QDBusConnection::sessionBus().lastError().message());
        res = false;
    } else {
        appLaunchInterface->setTimeout(10000);
        QDBusReply<void> reply = appLaunchInterface->call("LaunchAppWithArguments", "/usr/share/applications/ukui-control-center.desktop", QStringList{"-m", "search"});
        if(reply.isValid()) {
            res = true;
        } else {
            qWarning() << "ProcessManager dbus called failed!" << reply.error();
            res = false;
        }
    }
    if (appLaunchInterface) {
        delete appLaunchInterface;
        appLaunchInterface = nullptr;
    }

    if (!res) {
        //打开控制面板对应页面
        QProcess::startDetached("ukui-control-center", {"-m", "search"});
    }

}
