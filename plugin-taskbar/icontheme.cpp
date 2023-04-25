#include "icontheme.h"

IconTheme::IconTheme(QQuickPaintedItem *parent)
    : QQuickPaintedItem(parent)
{

}

void IconTheme::setIcon(const QIcon &icon)
{
    m_icon = icon;
}

void IconTheme::setIconFromName(const QString &iconName)
{
    if(!QIcon::hasThemeIcon(iconName)) {
        qWarning() << "Error: setIconFromName, icon dose not exist. name:" << iconName;
        m_icon = QIcon::fromTheme("application-x-desktop");
        return;
    }
    m_icon = QIcon::fromTheme(iconName, m_icon);
}

void IconTheme::setDefaultIcon()
{
    QString defaultIconPath = "/usr/share/ukui-panel/panel/img/application-x-desktop.png";
    if (!QFile::exists(defaultIconPath)) {
        qWarning() << "Error: setDefaultIcon, icon path does not exist. path:" << defaultIconPath;
        return;
    }
    m_icon = QIcon("/usr/share/ukui-panel/panel/img/application-x-desktop.png");
}
void IconTheme::paint(QPainter *painter)
{
    if (m_icon.isNull()) {
        setDefaultIcon();
        return;
    }
    m_icon.paint(painter, boundingRect().toRect());
}
