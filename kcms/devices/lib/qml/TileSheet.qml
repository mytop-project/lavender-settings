// SPDX-FileCopyrightText: 2026 Onii Mediaworks
// SPDX-License-Identifier: GPL-2.0-or-later
// The Devices quick setting's sheet (section 9, screen D): connected devices, each with Ring and Send a file.
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Dialogs as Dialogs
import QtQuick.Layouts
import QtQuick.Window
import org.kde.kirigami as Kirigami

Window {
    id: sheet
    property DevicesClient client: DevicesClient {}
    property string sendTo
    title: i18nc("@title:window", "Devices")
    width: Kirigami.Units.gridUnit * 22
    height: Kirigami.Units.gridUnit * 18
    color: Kirigami.Theme.backgroundColor

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Kirigami.Units.largeSpacing
        Kirigami.Heading {
            text: i18nc("@title", "Connected devices")
            level: 2
        }
        QQC2.Label {
            visible: sheet.client.connected.length === 0
            text: i18nc("@info", "None connected")
            color: Kirigami.Theme.disabledTextColor
        }
        Repeater {
            model: sheet.client.connected
            delegate: RowLayout {
                required property var modelData
                Layout.fillWidth: true
                Kirigami.Icon {
                    source: Kinds.icon(modelData.kind)
                    Layout.preferredWidth: Kirigami.Units.iconSizes.medium
                    Layout.preferredHeight: Kirigami.Units.iconSizes.medium
                }
                QQC2.Label {
                    text: modelData.name
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                }
                QQC2.Button {
                    text: i18nc("@action:button", "Ring")
                    onClicked: sheet.client.ring(modelData.id)
                }
                QQC2.Button {
                    text: i18nc("@action:button", "Send a file")
                    onClicked: {
                        sheet.sendTo = modelData.id
                        files.open()
                    }
                }
            }
        }
        Item { Layout.fillHeight: true }
        QQC2.Button {
            text: i18nc("@action:button", "Close")
            Layout.alignment: Qt.AlignRight
            onClicked: sheet.close()
        }
    }
    Dialogs.FileDialog {
        id: files
        onAccepted: sheet.client.sendFile(sheet.sendTo, selectedFile)
    }
}
