

#ifndef UKUI_PANEL_WIDGET_CONTENT_H
#define UKUI_PANEL_WIDGET_CONTENT_H

#include <QUrl>
#include <QString>

namespace UkuiPanel {

class WidgetMetadata;
class WidgetContentPrivate;

/**
 * widget包内的文件映射
 */
class WidgetContent
{
public:
    WidgetContent() = delete;
    explicit WidgetContent(const WidgetMetadata &metaData);
    virtual ~WidgetContent();

    QString main() const;
    QString data() const;

    // 获取文件的绝对路径
    QString filePath(const QString &name) const;

    // 获取文件文件的Url
    QUrl fileUrl(const QString &name) const;

private:
    WidgetContentPrivate *d {nullptr};
};

} // UkuiPanel

#endif //UKUI_PANEL_WIDGET_CONTENT_H
