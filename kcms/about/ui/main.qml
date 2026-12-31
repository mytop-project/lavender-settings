// SPDX-FileCopyrightText: 2026 Onii Mediaworks
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kcmutils as KCM
import com.oniimediaworks.rainbow.ui as RUi

// Only the host page type is KDE. The view and the data it consumes are Qt; spacing comes from mytop-ui's shared
// tokens (RUi.Tokens, tracker #1034).
KCM.SimpleKCM {
    id: root
    ColumnLayout {
        width: parent.width
        spacing: RUi.Tokens.spaceMd
        QQC2.Label {
            Layout.fillWidth: true
            text: qsTr("About this System")
            font.pointSize: 18
            font.bold: true
            wrapMode: Text.Wrap
        }
        QQC2.Label {
            Layout.fillWidth: true
            text: qsTr("Software")
            font.bold: true
        }
        Repeater {
            model: kcm.software
            delegate: InfoRow {
                required property var modelData
                Layout.fillWidth: true
                title: modelData.label
                value: modelData.value
            }
        }
        QQC2.Label {
            Layout.fillWidth: true
            Layout.topMargin: RUi.Tokens.spaceSm
            text: qsTr("Hardware")
            font.bold: true
        }
        Repeater {
            model: kcm.hardware
            delegate: InfoRow {
                required property var modelData
                Layout.fillWidth: true
                title: modelData.label
                value: modelData.value
            }
        }
        QQC2.Button {
            objectName: "lavenderAboutCopyDetails"
            Layout.alignment: Qt.AlignRight
            text: qsTr("Copy details")
            icon.name: "edit-copy"
            onClicked: kcm.copyDetails()
        }
    }
}
