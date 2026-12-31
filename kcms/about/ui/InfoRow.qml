// SPDX-FileCopyrightText: 2026 Onii Mediaworks
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import com.oniimediaworks.rainbow.ui as RUi

GridLayout {
    id: row
    property string title
    property string value
    columns: width < 400 ? 1 : 2
    columnSpacing: RUi.Tokens.spaceLg
    rowSpacing: RUi.Tokens.spaceXs

    QQC2.Label {
        Layout.preferredWidth: row.columns === 2 ? 180 : -1
        Layout.fillWidth: row.columns === 1
        Layout.alignment: Qt.AlignTop
        text: row.title
        wrapMode: Text.Wrap
        textFormat: Text.PlainText
    }
    QQC2.Label {
        Layout.fillWidth: true
        text: row.value
        wrapMode: Text.WrapAnywhere
        textFormat: Text.PlainText
        Accessible.name: row.title + ": " + row.value
    }
}
