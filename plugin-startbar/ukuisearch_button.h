#ifndef SEARCHBUTTON_H
#define SEARCHBUTTON_H

#include <QToolButton>
#include <QMouseEvent>
#include <QGSettings>
#include <QApplication>
#include <QDesktopWidget>
#include <QHBoxLayout>
#include <QLabel>
#include "../panel/common/common.h"


class SearchButton : public QToolButton
{
    Q_OBJECT
public:
    SearchButton(QWidget *parent = nullptr);
    ~SearchButton();

    enum PanelPosition{
        Bottom = 0, //!< The bottom side of the screen.
        Top,    //!< The top side of the screen.
        Left,   //!< The left side of the screen.
        Right   //!< The right side of the screen.
    };


    bool isHorizontalPanel();
    QRect caculateMenuPosition(const QPoint &absolutePos, const QSize &windowSize);
    void setPressColor();
    void setHoverColor();
    void setNormalColor();
    void updateSize();
    void updateStyle();
    void openSearchSettings();

protected:
    void mousePressEvent(QMouseEvent* e) override;
    void mouseReleaseEvent(QMouseEvent* e) override;
    void contextMenuEvent(QContextMenuEvent *e) override;
    void paintEvent(QPaintEvent *e) override;
    void enterEvent(QEvent *e) override;
    void leaveEvent(QEvent *e) override;

private:
    QGSettings *m_panelGSettings = nullptr;
    QGSettings *m_themeGSettings = nullptr;
    QHBoxLayout *m_layout = nullptr;
    QLabel *m_icon = nullptr;
    QLabel *m_text = nullptr;
    QColor m_backgroundColor;
    int m_panelSize = 46;
    int m_iconSize = 16;
    int m_panelPosition = 0;
};

#endif // SEARCHBUTTON_H
