// SPDX-FileCopyrightText: 2026 Onii Mediaworks
// SPDX-License-Identifier: GPL-2.0-or-later
// One paired device: kind icon, name and one status line (section 9, screen A).
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

QQC2.ItemDelegate {
    id: row
    property var device: ({})
    signal retryKdeConnect()
    readonly property string status: {
        if (device.kdeconnect === "only") return i18nc("@info", "KDE Connect device")
        if (device.kdeconnect !== "paired" && device.connection === "connected") return i18nc("@info", "KDE Connect not paired yet")
        return device.connection === "connected" ? i18nc("@info", "Connected") : i18nc("@info", "Not reachable")
    }
    implicitHeight: Math.max(Kirigami.Units.gridUnit * 3, implicitContentHeight + topPadding + bottomPadding)
    contentItem: RowLayout {
        Kirigami.Icon {
            source: Kinds.icon(row.device.kind)
            Layout.preferredWidth: Kirigami.Units.iconSizes.medium
            Layout.preferredHeight: Kirigami.Units.iconSizes.medium
        }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 0
            QQC2.Label {
                text: row.device.name ?? ""
                Layout.fillWidth: true
                elide: Text.ElideRight
            }
            QQC2.Label {
                text: row.status
                color: Kirigami.Theme.disabledTextColor
                font: Kirigami.Theme.smallFont
            }
        }
        QQC2.Button {
            visible: row.device.kdeconnect !== "paired" && row.device.kdeconnect !== "only" && row.device.connection === "connected"
            text: i18nc("@action:button", "Retry")
            onClicked: row.retryKdeConnect()
        }
    }
}
