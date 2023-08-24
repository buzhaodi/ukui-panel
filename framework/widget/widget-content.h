

#ifndef UKUI_PANEL_WIDGET_CONTENT_H
#define UKUI_PANEL_WIDGET_CONTENT_H

#include <QUrl>
#include <QString>

namespace UkuiPanel {

class WidgetMetadata;
class WidgetContentPrivate;

class WidgetContent
{
public:
    explicit WidgetContent(const WidgetMetadata &metaData);
    virtual ~WidgetContent();

    QString main() const;
    QString data() const;

    QString filePath(const QString &name) const;
    QUrl fileUrl(const QString &name) const;

private:
    WidgetContentPrivate *d {nullptr};
};

} // UkuiPanel

#endif //UKUI_PANEL_WIDGET_CONTENT_H
