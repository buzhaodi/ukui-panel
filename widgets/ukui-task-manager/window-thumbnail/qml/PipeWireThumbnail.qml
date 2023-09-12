/*
    SPDX-FileCopyrightText: 2020 Aleix Pol Gonzalez <aleixpol@kde.org>
    SPDX-FileCopyrightText: 2023 iaom <zhangpengfei@kylinos.cn>

    SPDX-License-Identifier: LGPL-2.0-or-later
*/

import QtQuick.Window 2.14
import org.ukui.windowThumbnail 1.0

PipeWireSourceItem {
    visible: waylandItem.nodeId > 0
    nodeId: waylandItem.nodeId

    anchors.fill: parent

    ScreenCastingRequest {
        id: waylandItem
        uuid: toolTipDelegate.Window.visibility === Window.Hidden ? "" : thumbnailSourceItem.winId
    }
}
