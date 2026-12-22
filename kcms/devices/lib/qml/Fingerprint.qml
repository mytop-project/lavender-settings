// SPDX-FileCopyrightText: 2026 Onii Mediaworks
// SPDX-License-Identifier: GPL-2.0-or-later
// The security fingerprint: the first 16 hex digits, tap to show all of it.
import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

QQC2.ItemDelegate {
    id: root
    property string value
    property bool expanded: false
    implicitHeight: Math.max(Kirigami.Units.gridUnit * 2.5, implicitContentHeight + topPadding + bottomPadding)
    onClicked: expanded = !expanded
    contentItem: QQC2.Label {
        text: i18nc("@info", "Security fingerprint: %1", root.expanded ? root.value.replace(/(.{4})/g, "$1 ").trim()
                                                                       : root.value.slice(0, 16).replace(/(.{4})/g, "$1 ").trim() + (root.value.length > 16 ? " …" : ""))
        font.family: "monospace"
        wrapMode: Text.WrapAnywhere
        color: Kirigami.Theme.disabledTextColor
    }
}
