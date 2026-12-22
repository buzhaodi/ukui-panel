/*
    Render a PipeWire stream into a QtQuick scene as a standard Item
    SPDX-FileCopyrightText: 2020 Aleix Pol Gonzalez <aleixpol@kde.org>
    SPDX-FileContributor: iaom <zhangpengfei@kylinos.cn>

    SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
*/

#ifndef PIPEWIRESOURCEITEM_H
#define PIPEWIRESOURCEITEM_H

#include <QQuickItem>
#include <QImage>
#include <functional>

#include <pipewire/pipewire.h>
#include <spa/param/format-utils.h>
#include <spa/param/props.h>
#include <spa/param/video/format-utils.h>

struct DmaBufPlane;
class PipeWireSourceStream;
class QSGTexture;
class QOpenGLTexture;
typedef void *EGLImage;

class PipeWireSourceItem : public QQuickItem
{
Q_OBJECT
    Q_PROPERTY(uint nodeId READ nodeId WRITE setNodeId NOTIFY nodeIdChanged)
    Q_PROPERTY(QString windowUuid READ windowUuid WRITE setWindowUuid NOTIFY windowUuidChanged)
    Q_PROPERTY(bool hasFrame READ hasFrame NOTIFY frameStateChanged)
    Q_PROPERTY(bool liveFrame READ liveFrame NOTIFY frameStateChanged)

public:
    PipeWireSourceItem(QQuickItem *parent = nullptr);
    ~PipeWireSourceItem() override;

    QSGNode *updatePaintNode(QSGNode *node, UpdatePaintNodeData *data) override;
    Q_SCRIPTABLE QString error() const;

    void setNodeId(uint nodeId);
    uint nodeId() const
    {
        return m_nodeId;
    }

    QString windowUuid() const { return m_windowUuid; }
    void setWindowUuid(const QString &uuid);
    bool hasFrame() const { return m_hasFrame; }
    bool liveFrame() const { return m_liveFrame; }
    void componentComplete() override;
    void releaseResources() override;

Q_SIGNALS:
    void nodeIdChanged(uint nodeId);
    void windowUuidChanged();
    void frameStateChanged();

private:
    void itemChange(ItemChange change, const ItemChangeData &data) override;
    void updateTextureDmaBuf(const QVector<DmaBufPlane> &plane, uint32_t format);
    void updateTextureImage(const QImage &image);
    void presentFrame(const QImage &image, bool live);

    uint m_nodeId = 0;
    QString m_windowUuid;
    bool m_hasFrame = false;
    bool m_liveFrame = false;
    bool m_blackLogged = false;
    std::function<QSGTexture *()> m_createNextTexture;
    QScopedPointer<PipeWireSourceStream> m_stream;
    QScopedPointer<QOpenGLTexture> m_texture;

    EGLImage m_image = nullptr;
    bool m_needsRecreateTexture = false;
};

#endif // PIPEWIRESOURCEITEM_H
