/*
 * Copyright (C) 2019 Tianjin KYLIN Information Technology Co., Ltd.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU  Lesser General Public License as published by
 * the Free Software Foundation; either version 2.1, or (at your option)
 * any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, see <http://www.gnu.org/licenses/&gt;.
 *
 */

#include "statusnotifier_storagearrow.h"
#include "statusnotifierbutton.h"
#include "../panel/customstyle.h"
#include <QApplication>

StatusNotifierStorageArrow::StatusNotifierStorageArrow(IUKUIPanelPlugin* plugin, QWidget *parent):
    StatusNotifierButtonAbstract(parent),
    mPlugin(plugin)
{
    mParent=parent;
    this->setParent(parent);
    this->setAcceptDrops(true);


    systemThemeChanges();
    //设置按钮属性
    this->setProperty("useButtonPalette",true);
    this->setAutoRaise(true);
    this->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setHoverBtnProperty();

    const QByteArray id(UKUI_PANEL_SETTINGS);
    if(QGSettings::isSchemaInstalled(id)){
        mGsettings = new QGSettings(id);
        connect(mGsettings, &QGSettings::changed, this, [=] (const QString &key){
            if(key == PANEL_POSITION_KEY){
                mPanelPosition=mGsettings->get(PANEL_POSITION_KEY).toInt();
                setArrowIcon();
            }
        });
    }
    QTimer::singleShot(10,this,[=](){
       setArrowIcon();
    });
    this->setProperty("useIconHighlightEffect", 0x2);
    this->setContextMenuPolicy(Qt::PreventContextMenu); //不显示右键菜单并且不将事件往基类传递
}

StatusNotifierStorageArrow::~StatusNotifierStorageArrow()
{
    if(mThemeSettings) {
        delete(mThemeSettings);
        mThemeSettings = NULL;
    }
}

void StatusNotifierStorageArrow::dropEvent(QDropEvent *event){
}

void StatusNotifierStorageArrow::dragEnterEvent(QDragEnterEvent *event){
    const StatusNotifierButtonMimeData *mimeData = qobject_cast<const StatusNotifierButtonMimeData*>(event->mimeData());
    if (mimeData && mimeData->button()){
        if(mGsettings){
            mGsettings->set(SHOW_STATUSNOTIFIER_BUTTON,true);
            setArrowIcon();
        }
        emit addButton(mimeData->button(), this);
    }
    event->accept();
    QToolButton::dragEnterEvent(event);
}

void StatusNotifierStorageArrow::dragLeaveEvent(QDragLeaveEvent *event)
{
    update();
    event->accept();
}

void StatusNotifierStorageArrow::mousePressEvent(QMouseEvent *e)
{
   setPressBtnProperty();
}

void StatusNotifierStorageArrow::mouseReleaseEvent(QMouseEvent *e)
{
    setHoverBtnProperty();

    if(e->button() == Qt::LeftButton){
        if(mPlugin->panel()->isHorizontal()){
            if(mGsettings->get(SHOW_STATUSNOTIFIER_BUTTON).toBool()){
                setIcon(QIcon::fromTheme("ukui-start-symbolic"));
                mGsettings->set(SHOW_STATUSNOTIFIER_BUTTON,false);
            }
            else{
                setIcon(QIcon::fromTheme("ukui-end-symbolic"));
                mGsettings->set(SHOW_STATUSNOTIFIER_BUTTON,true);
            }
        }
        else{
            if(mGsettings->get(SHOW_STATUSNOTIFIER_BUTTON).toBool()){
                setIcon(QIcon::fromTheme("ukui-up-symbolic"));
                mGsettings->set(SHOW_STATUSNOTIFIER_BUTTON,false);
            }
            else{
                setIcon(QIcon::fromTheme("ukui-down-symbolic"));
                mGsettings->set(SHOW_STATUSNOTIFIER_BUTTON,true);
            }
        }
    }
    QToolButton::mouseReleaseEvent(e);
}

void StatusNotifierStorageArrow::setArrowIcon()
{
    if(mPlugin->panel()->isHorizontal()){
        if(mGsettings->get(SHOW_STATUSNOTIFIER_BUTTON).toBool()){
            setIcon(QIcon::fromTheme("ukui-end-symbolic"));
        }
        else{
            setIcon(QIcon::fromTheme("ukui-start-symbolic"));
        }
    }else{
        if(mGsettings->get(SHOW_STATUSNOTIFIER_BUTTON).toBool()){
            setIcon(QIcon::fromTheme("ukui-down-symbolic"));
        }
        else{
            setIcon(QIcon::fromTheme("ukui-up-symbolic"));
        }
    }
}

void StatusNotifierStorageArrow::systemThemeChanges()
{
    //主题变化 重新设置按钮背景颜色属性
    const QByteArray styleId(ORG_UKUI_STYLE);
    if(QGSettings::isSchemaInstalled(styleId)){
        mThemeSettings = new QGSettings(styleId);
        connect(mThemeSettings, &QGSettings::changed, this, [=] (const QString &key){
            if(key == STYLE_NAME) {
                setHoverBtnProperty();
            }
        });
    }
}

void StatusNotifierStorageArrow::resizeEvent(QResizeEvent *event){
    if (mPlugin->panel()->isHorizontal())
    {
        this->setIconSize(QSize(this->width()*0.5,this->width()*0.5));
    }
    else
    {
        this->setIconSize(QSize(this->height()*0.5,this->height()*0.5));
    }

    QToolButton::resizeEvent(event);
}

void StatusNotifierStorageArrow::paintEvent(QPaintEvent *event)
{
    if (mPlugin->panel()->isHorizontal()) {
        this->setFixedSize(mPlugin->panel()->panelSize()*0.7, mPlugin->panel()->panelSize()*0.7);
    } else {
        this->setFixedSize(mPlugin->panel()->panelSize()*0.7, mPlugin->panel()->panelSize()*0.7);
    }
    QToolButton::paintEvent(event);
}

void StatusNotifierStorageArrow::mouseMoveEvent(QMouseEvent *e)
{
    QDrag *drag = new QDrag(this);
    drag->exec();
    drag->deleteLater();
}
void StatusNotifierStorageArrow::setHoverBtnProperty()
{
    if(mThemeSettings) {
        QStringList allKeys = mThemeSettings->keys();
        if(allKeys.contains(STYLE_NAME)) {
            QPalette pal = qApp->palette();
            QColor col = pal.color(QPalette::Active, QPalette::ButtonText);
            QString styleName = mThemeSettings->get(STYLE_NAME).toString();
            if(styleName==STYLE_NAME_KEY_DARK || styleName==STYLE_NAME_KEY_BLACK) {
                col.setAlphaF(mBlackHoverBtnAlphaF);
            } else if(styleName==STYLE_NAME_KEY_LIGHT || styleName==STYLE_NAME_KEY_WHITE || styleName==STYLE_NAME_KEY_DEFAULT) {
                col.setAlphaF(mLightHoverBtnAlphaF);
            }
            pal.setColor(QPalette::Button, col);
            this->setPalette(pal);
        }
    }
}

void StatusNotifierStorageArrow::setPressBtnProperty()
{
    if(mThemeSettings) {
        QStringList allKeys = mThemeSettings->keys();
        if(allKeys.contains(STYLE_NAME)) {
            QPalette pal = qApp->palette();
            QColor col = pal.color(QPalette::Active, QPalette::ButtonText);
            QString styleName = mThemeSettings->get(STYLE_NAME).toString();
            if(styleName==STYLE_NAME_KEY_DARK || styleName==STYLE_NAME_KEY_BLACK) {
                col.setAlphaF(mBlackPressBtnAlphaF);
            } else if(styleName==STYLE_NAME_KEY_LIGHT || styleName==STYLE_NAME_KEY_WHITE || styleName==STYLE_NAME_KEY_DEFAULT) {
                col.setAlphaF(mLightPressBtnAlphaF);
            }
            pal.setColor(QPalette::Button, col);
            this->setPalette(pal);
        }
    }
}
