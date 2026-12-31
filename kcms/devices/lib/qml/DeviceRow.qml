// SPDX-FileCopyrightText: 2026 Onii Mediaworks
// SPDX-License-Identifier: GPL-2.0-or-later
// One paired device: kind icon, name and one status line (section 9, screen A). The status is glyph + word from
// mytop-ui (RUi.StatusLabel, tracker #1034), never colour alone.
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import com.oniimediaworks.rainbow.ui as RUi

QQC2.ItemDelegate {
    id: row
    property var device: ({})
    signal retryKdeConnect()
    readonly property string status: {
        if (device.kdeconnect === "only") return i18nc("@info", "KDE Connect device")
        if (device.kdeconnect !== "paired" && device.connection === "connected") return i18nc("@info", "KDE Connect not paired yet")
        return device.connection === "connected" ? i18nc("@info", "Connected") : i18nc("@info", "Not reachable")
    }
    readonly property string statusTone: {
        if (device.kdeconnect === "only") return "info"
        if (device.kdeconnect !== "paired" && device.connection === "connected") return "caution"
        return device.connection === "connected" ? "ok" : "neutral"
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
            RUi.StatusLabel {
                text: row.status
                tone: row.statusTone
                Layout.fillWidth: true
            }
        }
        QQC2.Button {
            visible: row.device.kdeconnect !== "paired" && row.device.kdeconnect !== "only" && row.device.connection === "connected"
            text: i18nc("@action:button", "Retry")
            onClicked: row.retryKdeConnect()
        }
    }
}
