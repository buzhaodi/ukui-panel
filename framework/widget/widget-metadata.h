

#ifndef UKUI_PANEL_WIDGET_METADATA_H
#define UKUI_PANEL_WIDGET_METADATA_H

#include <QDir>
#include <QString>
#include <QVariant>
#include <QJsonObject>

namespace UkuiPanel {

class WidgetMetadata
{
public:
    WidgetMetadata() = default;
    explicit WidgetMetadata(const QString &root);

public:
    bool isValid() const;
    const QDir &root() const;

    QString id() const;
    QString icon() const;
    QString name() const;
    QString tooltip() const;
    QString version() const;
    QString website() const;
    QString bugReport() const;
    QString description() const;
    QVariantList authors() const;
    QVariantMap contents() const;
    QString translations() const;
    QVariantMap config() const;

private:
    void init();
    static QString localeKey(const QString &key) ;

private:
    bool m_isValid {false};
    QString m_id;

    QDir m_root;
    QJsonObject m_object;
};

} // UkuiPanel

#endif //UKUI_PANEL_WIDGET_METADATA_H
