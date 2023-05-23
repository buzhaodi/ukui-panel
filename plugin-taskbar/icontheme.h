#ifndef ICONTHEME_H
#define ICONTHEME_H

#include <QtQuick/QQuickPaintedItem>
#include <QIcon>

class IconTheme : public QQuickPaintedItem
{
    Q_OBJECT
    Q_PROPERTY(QString iconName WRITE setIconFromName)
    Q_PROPERTY(QIcon icon READ icon WRITE setIcon)

public:
    IconTheme(QQuickPaintedItem *parent = nullptr);

    QIcon icon() { return m_icon; }
    void setIcon(const QIcon &icon);

    void setIconFromName(const QString &iconName);
    void setDefaultIcon();
    void paint(QPainter *painter);

private:
    QIcon m_icon;
};


#endif // ICONTHEME_H
