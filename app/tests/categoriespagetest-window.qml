// SPDX-FileCopyrightText: 2026 Onii Mediaworks
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The sidebar page as Main.qml shows it, for categoriespagetest.

import QtQuick
import org.kde.kirigami as Kirigami
import org.kde.systemsettings

Kirigami.ApplicationWindow {
    id: root
    width: 480
    height: 720
    pageStack.initialPage: CategoriesPage {}
}
