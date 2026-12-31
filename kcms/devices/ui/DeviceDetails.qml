// SPDX-FileCopyrightText: 2026 Onii Mediaworks
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Screen B (tracker #1012 section 9): one paired device.

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Dialogs as Dialogs
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.kcmutils as KCM
import com.oniimediaworks.rainbow.devices as Devices
import com.oniimediaworks.rainbow.ui as RUi

KCM.SimpleKCM {
    id: page

    required property Devices.DevicesClient client
    required property string deviceId
    property var kcmObject: null
    readonly property var device: client.device(deviceId)
    readonly property bool kdeConnectOnly: device.kdeconnect === "only"
    property var grants: ({})

    title: device.name ?? ""

    Component.onCompleted: client.loadGrants(deviceId)
    Connections {
        target: page.client
        function onGrantsLoaded(peer, values) {
            if (peer === page.deviceId) {
                page.grants = values
            }
        }
        function onChanged() {
            // Forgotten: back to the list.
            if (!page.device.id && page.client.state === "ready") {
                kcm.pop()
            }
        }
    }

    footer: QQC2.ToolBar {
        contentItem: QQC2.Button {
            text: i18nc("@action:button", "Forget device")
            icon.name: "edit-delete-remove"
            // The danger ink from mytop-ui's shared tones: KDE's negative colour, moved until it reads on this ground.
            palette.buttonText: forgetTones.dangerInk
            onClicked: forgetDialog.open()
            RUi.NoticeColors {
                id: forgetTones
                ground: Kirigami.Theme.backgroundColor
                overlaySurface: Kirigami.Theme.alternateBackgroundColor
                card: Kirigami.Theme.backgroundColor
                onSurface: Kirigami.Theme.textColor
                onSurfaceMuted: Kirigami.Theme.disabledTextColor
                accent: Kirigami.Theme.highlightColor
                danger: Kirigami.Theme.negativeTextColor
            }
        }
    }

    ColumnLayout {
        width: parent.width
        spacing: Kirigami.Units.largeSpacing

        RowLayout {
            Kirigami.Icon {
                source: Devices.Kinds.icon(page.device.kind)
                Layout.preferredWidth: Kirigami.Units.iconSizes.huge
                Layout.preferredHeight: Kirigami.Units.iconSizes.huge
            }
            ColumnLayout {
                Layout.fillWidth: true
                Kirigami.Heading {
                    text: page.device.name ?? ""
                    level: 2
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                }
                RUi.StatusLabel {
                    text: page.device.connection === "connected" ? i18nc("@info", "Connected") : i18nc("@info", "Not reachable")
                    tone: page.device.connection === "connected" ? "ok" : "neutral"
                    Layout.fillWidth: true
                }
            }
        }
        Devices.Fingerprint {
            value: page.device.fingerprint ?? ""
            Layout.fillWidth: true
        }

        Kirigami.ListSectionHeader {
            text: i18nc("@title:group", "Actions")
            Layout.fillWidth: true
        }
        Flow {
            Layout.fillWidth: true
            spacing: Kirigami.Units.smallSpacing
            QQC2.Button {
                text: i18nc("@action:button", "Send a file")
                icon.name: "document-send"
                implicitHeight: Kirigami.Units.gridUnit * 2.5
                onClicked: fileDialog.open()
            }
            QQC2.Button {
                text: i18nc("@action:button", "Ring")
                icon.name: "preferences-desktop-notification-bell"
                implicitHeight: Kirigami.Units.gridUnit * 2.5
                onClicked: page.client.ring(page.deviceId)
            }
        }
        Kirigami.InlineMessage {
            Layout.fillWidth: true
            visible: !page.kdeConnectOnly && page.device.kdeconnect !== "paired"
            type: Kirigami.MessageType.Information
            text: i18nc("@info", "KDE Connect not paired yet")
            actions: Kirigami.Action {
                text: i18nc("@action:button", "Retry")
                onTriggered: page.client.retryKdeConnect(page.deviceId)
            }
        }

        Kirigami.ListSectionHeader {
            visible: !page.kdeConnectOnly
            text: i18nc("@title:group", "This device may")
            Layout.fillWidth: true
        }
        QQC2.SwitchDelegate {
            visible: !page.kdeConnectOnly
            Layout.fillWidth: true
            text: i18nc("@option:check", "Send apps to this device")
            checked: page.grants["send-apps"] === true
            onToggled: page.client.setGrant(page.deviceId, "send-apps", checked)
        }
        QQC2.SwitchDelegate {
            visible: !page.kdeConnectOnly
            Layout.fillWidth: true
            text: i18nc("@option:check", "Stream windows to and from this device")
            checked: page.grants["stream-windows"] === true
            onToggled: page.client.setGrant(page.deviceId, "stream-windows", checked)
        }
        QQC2.ItemDelegate {
            Layout.fillWidth: true
            visible: (page.device.kdeconnect_id ?? "") !== ""
            text: i18nc("@action:button", "KDE Connect features")
            icon.name: "kdeconnect"
            onClicked: if (page.kcmObject) page.kcmObject.openKdeConnect(page.device.kdeconnect_id)
        }
    }

    Dialogs.FileDialog {
        id: fileDialog
        onAccepted: page.client.sendFile(page.deviceId, selectedFile)
    }

    Kirigami.PromptDialog {
        id: forgetDialog
        title: i18nc("@title:window", "Forget %1?", page.device.name ?? "")
        subtitle: i18nc("@info", "It will be unpaired everywhere, including Windowcast and KDE Connect.")
        standardButtons: Kirigami.Dialog.NoButton
        customFooterActions: [
            Kirigami.Action {
                text: i18nc("@action:button", "Cancel")
                onTriggered: forgetDialog.close()
            },
            Kirigami.Action {
                text: i18nc("@action:button", "Forget")
                icon.name: "edit-delete-remove"
                onTriggered: {
                    page.client.forget(page.deviceId)
                    forgetDialog.close()
                }
            }
        ]
    }

    Kirigami.InlineMessage {
        anchors.bottom: parent.bottom
        width: parent.width
        type: Kirigami.MessageType.Error
        text: page.client.error
        visible: text.length > 0
    }
}
