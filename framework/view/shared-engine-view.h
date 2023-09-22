
#ifndef UKUI_PANEL_SHARED_ENGINE_VIEW_H
#define UKUI_PANEL_SHARED_ENGINE_VIEW_H

#include <QQmlEngine>
#include <QQmlContext>
#include <QQuickWindow>

namespace UkuiPanel {

class SharedEngineViewPrivate;

class SharedEngineView : public QQuickWindow
{
    Q_OBJECT
    friend class SharedEngineViewPrivate;
public:
    enum ResizeMode { SizeViewToRootObject, SizeRootObjectToView };

    static QQmlEngine *sharedEngine();

    explicit SharedEngineView(QWindow *parent = nullptr);
    QQmlEngine *engine() const;
    QQmlContext *rootContext() const;
    QQuickItem *rootObject() const;
    void setResizeMode(SharedEngineView::ResizeMode resizeMode);

public Q_SLOTS:
    void setSource(const QUrl &source) const;

protected:
    void resizeEvent(QResizeEvent *event) override;

private Q_SLOTS:
    void continueCreate() const;
    void updateViewSize() const;

private:
    SharedEngineViewPrivate *d {nullptr};
};

} // UkuiPanel

#endif //UKUI_PANEL_SHARED_ENGINE_VIEW_H
