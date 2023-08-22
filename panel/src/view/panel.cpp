

#include "panel.h"

#include <QUrl>

namespace UkuiPanel {

Panel::Panel(QWindow *parent) : QQuickView(parent)
{
    setResizeMode(QQuickView::SizeRootObjectToView);
    resize(600, 400);

    const QUrl url(QStringLiteral("qrc:/main.qml"));
    setSource(url);
}

} // UkuiPanel
