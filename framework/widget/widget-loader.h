
#ifndef UKUI_PANEL_WIDGET_LOADER_H
#define UKUI_PANEL_WIDGET_LOADER_H

#include <QObject>
#include <QString>

namespace UkuiPanel {

class Widget;
class WidgetMetadata;
class WidgetLoaderPrivate;

class WidgetLoader : public QObject
{
    Q_OBJECT
public:
    explicit WidgetLoader(QObject *parent=nullptr);
    ~WidgetLoader() override;

    Widget *loadWidget(const QString &id);

private:
    WidgetMetadata loadMetaData(const QString &id);

private:
    WidgetLoaderPrivate *d {nullptr};

};

} // UkuiPanel

#endif //UKUI_PANEL_WIDGET_LOADER_H
