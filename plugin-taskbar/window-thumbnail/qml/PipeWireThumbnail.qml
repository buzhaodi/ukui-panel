/*
    SPDX-FileCopyrightText: 2020 Aleix Pol Gonzalez <aleixpol@kde.org>
    SPDX-FileCopyrightText: 2023 iaom <zhangpengfei@kylinos.cn>

    SPDX-License-Identifier: LGPL-2.0-or-later
*/

import QtQuick.Window 2.12
import org.ukui.panel.windowThumbnail 1.0

PipeWireSourceItem {
    id: pipewiresourceItem
    property string winUuid

    visible: waylandItem.nodeId > 0
    nodeId: waylandItem.nodeId

    anchors.fill: parent

    ScreenCastingRequest {
        id: waylandItem
        uuid: pipewiresourceItem.winUuid;
    }
}
