// SPDX-FileCopyrightText: 2026 Onii Mediaworks
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Screen C (tracker #1012 section 9): the network explanation, then choose, show a code, compare, the end.
// Confirming the codes pairs the device for everything (Onii Rainbow, Windowcast, KDE Connect); there is no
// KDE Connect option (Q-C3).

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.kcmutils as KCM
import com.oniimediaworks.rainbow.devices as Devices

KCM.SimpleKCM {
    id: page

    required property Devices.DevicesClient client
    readonly property var session: client.session
    readonly property string step: session.step ?? ""

    title: i18nc("@title", "Pair a device")

    Component.onCompleted: {
        if (client.networkAcknowledged && (step === "" || step === "ended" || step === "success")) {
            client.startPairing()
        }
    }
    Component.onDestruction: {
        if (step !== "" && step !== "ended" && step !== "success") {
            client.cancel()
        }
    }

    footer: QQC2.ToolBar {
        contentItem: RowLayout {
            QQC2.Button {
                visible: !page.client.networkAcknowledged
                text: i18nc("@action:button", "Continue")
                Layout.fillWidth: true
                onClicked: {
                    page.client.acknowledgeNetwork()
                    page.client.startPairing()
                }
            }
            QQC2.Button {
                visible: page.step === "invite" || page.step === "progress"
                text: i18nc("@action:button", "Cancel")
                Layout.fillWidth: true
                onClicked: page.client.cancel()
            }
            // Cancel first, the confirmation last (section 9 global rules).
            QQC2.Button {
                visible: page.step === "compare"
                text: i18nc("@action:button", "They don't match")
                Layout.fillWidth: true
                onClicked: page.client.reject()
            }
            QQC2.Button {
                visible: page.step === "compare"
                text: i18nc("@action:button", "Codes match")
                highlighted: true
                Layout.fillWidth: true
                onClicked: page.client.accept()
            }
            QQC2.Button {
                visible: page.step === "ended"
                text: i18nc("@action:button", "Try again")
                Layout.fillWidth: true
                onClicked: page.client.retry()
            }
            QQC2.Button {
                visible: page.step === "success"
                text: i18nc("@action:button", "Done")
                highlighted: true
                Layout.fillWidth: true
                onClicked: kcm.pop()
            }
        }
    }

    ColumnLayout {
        width: parent.width
        spacing: Kirigami.Units.largeSpacing

        // First time only: what pairing opens on this network.
        ColumnLayout {
            visible: !page.client.networkAcknowledged
            Layout.fillWidth: true
            Kirigami.Heading {
                text: i18nc("@title", "Before you pair")
                level: 2
            }
            QQC2.Label {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: i18nc("@info", "While you pair, this device answers other devices on this network that look for it, and opens a port for the device you pair with. Only a device whose code you confirm becomes trusted. Pair on a network you trust.")
            }
        }

        // Choose
        ColumnLayout {
            visible: page.client.networkAcknowledged && page.step === "choose"
            Layout.fillWidth: true
            spacing: Kirigami.Units.largeSpacing

            Kirigami.ListSectionHeader {
                text: i18nc("@title:group", "Nearby")
                Layout.fillWidth: true
            }
            QQC2.Label {
                visible: page.client.nearby.length === 0
                text: i18nc("@info", "Looking for devices offering to pair…")
                color: Kirigami.Theme.disabledTextColor
            }
            Repeater {
                model: page.client.nearby
                delegate: QQC2.ItemDelegate {
                    required property var modelData
                    Layout.fillWidth: true
                    implicitHeight: Kirigami.Units.gridUnit * 3
                    text: modelData.name
                    icon.name: Devices.Kinds.icon(modelData.kind)
                    onClicked: page.client.select(modelData.id)
                }
            }
            QQC2.Button {
                text: i18nc("@action:button", "Show a code")
                icon.name: "view-barcode-qr"
                Layout.fillWidth: true
                implicitHeight: Kirigami.Units.gridUnit * 2.5
                onClicked: page.client.invite()
            }
            Kirigami.ListSectionHeader {
                text: i18nc("@title:group", "Enter a code")
                Layout.fillWidth: true
            }
            QQC2.TextField {
                id: address
                Layout.fillWidth: true
                placeholderText: i18nc("@info:placeholder", "Address shown on the other device")
                inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText
            }
            QQC2.TextField {
                id: code
                Layout.fillWidth: true
                placeholderText: i18nc("@info:placeholder", "Code")
                inputMethodHints: Qt.ImhDigitsOnly
            }
            QQC2.Button {
                text: i18nc("@action:button", "Pair")
                enabled: address.text.trim().length > 0 && code.text.trim().length > 0
                Layout.fillWidth: true
                onClicked: page.client.join(address.text, code.text)
            }
        }

        // Show a code: QR plus the short code; scanning is optional, the camera is never needed.
        ColumnLayout {
            visible: page.step === "invite"
            Layout.fillWidth: true
            spacing: Kirigami.Units.largeSpacing
            Loader {
                Layout.alignment: Qt.AlignHCenter
                Layout.preferredWidth: Kirigami.Units.gridUnit * 12
                Layout.preferredHeight: Kirigami.Units.gridUnit * 12
                active: page.step === "invite" && (page.session.qr ?? "") !== ""
                source: Qt.resolvedUrl("QrCode.qml")
                onLoaded: item.content = Qt.binding(() => page.session.qr ?? "")
            }
            QQC2.Label {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                text: i18nc("@info", "On the other device, pick this one, or enter:")
                wrapMode: Text.Wrap
            }
            Kirigami.SelectableLabel {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                text: page.session.address ?? ""
                font.pointSize: Kirigami.Theme.defaultFont.pointSize * 1.3
            }
            QQC2.Label {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                text: Devices.Kinds.groupCode(page.session.code ?? "")
                font.pointSize: Kirigami.Theme.defaultFont.pointSize * 2.5
                font.bold: true
                font.family: "monospace"
            }
        }

        // Compare
        ColumnLayout {
            visible: page.step === "compare"
            Layout.fillWidth: true
            spacing: Kirigami.Units.largeSpacing
            RowLayout {
                Layout.alignment: Qt.AlignHCenter
                Kirigami.Icon {
                    source: Devices.Kinds.icon(page.session.peer ? page.session.peer.kind : "")
                    Layout.preferredWidth: Kirigami.Units.iconSizes.large
                    Layout.preferredHeight: Kirigami.Units.iconSizes.large
                }
                Kirigami.Heading {
                    text: page.session.peer ? page.session.peer.name : ""
                    level: 2
                }
            }
            QQC2.Label {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                text: Devices.Kinds.groupCode(page.session.comparison ?? "")
                font.pointSize: Kirigami.Theme.defaultFont.pointSize * 3
                font.bold: true
                font.family: "monospace"
            }
            QQC2.Label {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                text: i18nc("@info", "Do the codes match?")
            }
        }

        // Progress
        ColumnLayout {
            visible: page.step === "progress"
            Layout.fillWidth: true
            QQC2.BusyIndicator {
                Layout.alignment: Qt.AlignHCenter
                running: visible
            }
            QQC2.Label {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                text: i18nc("@info", "Waiting for the other device…")
            }
        }

        // The end
        Kirigami.PlaceholderMessage {
            visible: page.step === "ended"
            Layout.fillWidth: true
            icon.name: "dialog-warning"
            text: {
                switch (page.session.end) {
                case "expired": return i18nc("@info", "The code expired")
                case "cancelled": return i18nc("@info", "Pairing stopped")
                case "rejected": return i18nc("@info", "Nothing was paired")
                case "mismatch": return i18nc("@info", "The codes did not match")
                default: return i18nc("@info", "Pairing failed")
                }
            }
            explanation: page.session.message ?? ""
        }
        Kirigami.PlaceholderMessage {
            visible: page.step === "success"
            Layout.fillWidth: true
            icon.name: "dialog-ok"
            text: i18nc("@info", "Paired with %1", page.session.message ?? "")
            explanation: {
                const d = page.client.paired.find(x => x.name === page.session.message)
                return d && d.kdeconnect !== "paired" ? i18nc("@info", "KDE Connect will finish pairing when it is running.") : ""
            }
        }
    }

    Kirigami.InlineMessage {
        anchors.bottom: parent.bottom
        width: parent.width
        type: Kirigami.MessageType.Error
        text: page.client.error
        visible: text.length > 0
    }
}
