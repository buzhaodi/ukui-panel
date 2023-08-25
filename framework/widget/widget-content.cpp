

#include "widget-content.h"
#include "widget-metadata.h"

#include <QVariant>
#include <QDebug>

using namespace UkuiPanel;

namespace UkuiPanel {

class WidgetContentPrivate
{
    friend class WidgetContent;
public:
    explicit WidgetContentPrivate(const WidgetMetadata &m) : contentsRoot(m.root()), contents(m.contents())
    {

    }

private:
    QDir contentsRoot;
    QVariantMap contents;
};

}


WidgetContent::WidgetContent(const WidgetMetadata &metaData) : d(new WidgetContentPrivate(metaData))
{

}

WidgetContent::~WidgetContent()
{
    if (d) {
        delete d;
        d = nullptr;
    }
}

QString WidgetContent::main() const
{
    if (d->contents.contains("Main")) {
        return d->contents.value("Main").toString();
    }

    return {};
}

QString WidgetContent::data() const
{
    if (d->contents.contains("Data")) {
        return d->contents.value("Data").toString();
    }

    return {};
}

QString WidgetContent::filePath(const QString &name) const
{
    if (!d->contents.contains(name)) {
        return {};
    }

    QString value = d->contents.value(name).toString();
    return d->contentsRoot.absoluteFilePath(value);
}

QUrl WidgetContent::fileUrl(const QString &name) const
{
    if (!d->contents.contains(name)) {
        return {};
    }

    QString value = d->contents.value(name).toString();
    return QUrl::fromLocalFile(d->contentsRoot.absoluteFilePath(value));
}
