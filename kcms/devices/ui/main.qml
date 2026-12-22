// SPDX-FileCopyrightText: 2026 Onii Mediaworks
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Screen A (tracker #1012 section 9): This device, Paired, Nearby, and Pair a device at the bottom.

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.kcmutils as KCM
import com.oniimediaworks.rainbow.devices as Devices

KCM.SimpleKCM {
    id: root

    property Devices.DevicesClient client: Devices.DevicesClient {}

    function openPairing() {
        kcm.push("PairPage.qml", { client: root.client })
    }
    function openDevice(id) {
        kcm.push("DeviceDetails.qml", { client: root.client, deviceId: id, kcmObject: kcm })
    }

    // A comparison that starts while the page is open (or the page opened from the pairing notification)
    // goes straight to screen C's comparison step.
    Connections {
        target: root.client
        function onChanged() {
            if (root.client.session.step === "compare" && kcm.depth === 1) {
                root.openPairing()
            }
        }
    }

    footer: QQC2.ToolBar {
        visible: root.client.state === "ready"
        contentItem: QQC2.Button {
            text: i18nc("@action:button", "Pair a device")
            icon.name: "list-add"
            Layout.fillWidth: true
            onClicked: root.openPairing()
        }
    }

    Kirigami.PlaceholderMessage {
        anchors.centerIn: parent
        width: parent.width - Kirigami.Units.gridUnit * 4
        visible: root.client.state === "disconnected"
        icon.name: "network-disconnect"
        text: i18nc("@info", "The Onii Rainbow agent is not running")
        explanation: i18nc("@info", "Pairing needs the agent. It starts on its own when it is installed.")
    }

    Kirigami.PlaceholderMessage {
        anchors.centerIn: parent
        width: parent.width - Kirigami.Units.gridUnit * 4
        visible: root.client.state === "read-failed"
        icon.name: "dialog-error"
        text: i18nc("@info", "Your devices could not be read")
        explanation: root.client.stateMessage
        helpfulAction: Kirigami.Action {
            text: i18nc("@action:button", "Try again")
            icon.name: "view-refresh"
            onTriggered: root.client.refresh()
        }
    }

    QQC2.BusyIndicator {
        anchors.centerIn: parent
        visible: root.client.state === "loading"
        running: visible
    }

    ColumnLayout {
        visible: root.client.state === "ready"
        width: parent.width
        spacing: Kirigami.Units.largeSpacing

        // This device
        Kirigami.AbstractCard {
            Layout.fillWidth: true
            contentItem: ColumnLayout {
                spacing: Kirigami.Units.smallSpacing
                RowLayout {
                    Kirigami.Icon {
                        source: Devices.Kinds.icon(root.client.thisDevice.kind)
                        Layout.preferredWidth: Kirigami.Units.iconSizes.large
                        Layout.preferredHeight: Kirigami.Units.iconSizes.large
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        QQC2.Label {
                            text: root.client.thisDevice.name ?? ""
                            font.bold: true
                            Layout.fillWidth: true
                            elide: Text.ElideRight
                        }
                        QQC2.Label {
                            text: Devices.Kinds.label(root.client.thisDevice.kind)
                            color: Kirigami.Theme.disabledTextColor
                        }
                    }
                    QQC2.ToolButton {
                        icon.name: "edit-rename"
                        text: i18nc("@action:button", "Rename")
                        display: QQC2.AbstractButton.IconOnly
                        Layout.preferredWidth: Kirigami.Units.gridUnit * 2.5
                        Layout.preferredHeight: Kirigami.Units.gridUnit * 2.5
                        onClicked: renameDialog.open()
                    }
                }
                Devices.Fingerprint {
                    value: root.client.thisDevice.fingerprint ?? ""
                    Layout.fillWidth: true
                }
            }
        }

        Kirigami.PlaceholderMessage {
            Layout.fillWidth: true
            visible: root.client.paired.length === 0
            icon.name: "network-connect"
            text: i18nc("@info", "No devices paired yet")
            explanation: i18nc("@info", "Pair one to share notifications, files and apps between them.")
            helpfulAction: Kirigami.Action {
                text: i18nc("@action:button", "Pair a device")
                icon.name: "list-add"
                onTriggered: root.openPairing()
            }
        }

        Kirigami.ListSectionHeader {
            visible: root.client.paired.length > 0
            text: i18nc("@title:group", "Paired")
            Layout.fillWidth: true
        }
        Repeater {
            model: root.client.paired
            delegate: Devices.DeviceRow {
                required property var modelData
                Layout.fillWidth: true
                device: modelData
                onClicked: root.openDevice(modelData.id)
                onRetryKdeConnect: root.client.retryKdeConnect(modelData.id)
            }
        }

        Kirigami.ListSectionHeader {
            visible: root.client.nearby.length > 0
            text: i18nc("@title:group", "Nearby")
            Layout.fillWidth: true
        }
        Repeater {
            model: root.client.nearby
            delegate: QQC2.ItemDelegate {
                required property var modelData
                Layout.fillWidth: true
                implicitHeight: Math.max(Kirigami.Units.gridUnit * 3, implicitContentHeight + topPadding + bottomPadding)
                contentItem: RowLayout {
                    Kirigami.Icon {
                        source: Devices.Kinds.icon(modelData.kind)
                        Layout.preferredWidth: Kirigami.Units.iconSizes.medium
                        Layout.preferredHeight: Kirigami.Units.iconSizes.medium
                    }
                    QQC2.Label {
                        text: modelData.name
                        Layout.fillWidth: true
                        elide: Text.ElideRight
                    }
                    QQC2.Button {
                        text: i18nc("@action:button", "Pair")
                        onClicked: root.openPairing()
                    }
                }
            }
        }
    }

    Kirigami.PromptDialog {
        id: renameDialog
        title: i18nc("@title:window", "Rename this device")
        standardButtons: Kirigami.Dialog.Cancel | Kirigami.Dialog.Save
        onOpened: nameField.text = root.client.thisDevice.name ?? ""
        onAccepted: root.client.rename(nameField.text)
        QQC2.TextField {
            id: nameField
            maximumLength: 64
        }
    }

    Kirigami.InlineMessage {
        anchors.bottom: parent.bottom
        width: parent.width
        type: Kirigami.MessageType.Error
        text: root.client.error
        visible: text.length > 0
    }
}
