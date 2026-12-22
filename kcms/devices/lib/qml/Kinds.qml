// SPDX-FileCopyrightText: 2026 Onii Mediaworks
// SPDX-License-Identifier: GPL-2.0-or-later
pragma Singleton
import QtQuick

QtObject {
    function icon(kind) {
        switch (kind) {
        case "phone": return "smartphone"
        case "tablet": return "tablet"
        case "handheld": return "input-gamepad"
        default: return "computer"
        }
    }
    function label(kind) {
        switch (kind) {
        case "phone": return i18nc("@info device kind", "Phone")
        case "tablet": return i18nc("@info device kind", "Tablet")
        case "handheld": return i18nc("@info device kind", "Handheld")
        default: return i18nc("@info device kind", "Computer")
        }
    }
    // "482913" as "482 913", easier to compare out loud.
    function groupCode(code) {
        return code.length === 6 ? code.slice(0, 3) + " " + code.slice(3) : code
    }
}
