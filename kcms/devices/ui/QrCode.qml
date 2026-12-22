// SPDX-FileCopyrightText: 2026 Onii Mediaworks
// SPDX-License-Identifier: GPL-2.0-or-later
// The invitation as a QR code, drawn by KDE's Prison when it is installed (loaded through a Loader, so the page
// still works with the short code alone when it is not).
import QtQuick
import org.kde.prison as Prison

Prison.Barcode {
    property alias content: code.content
    id: code
    barcodeType: Prison.Barcode.QRCode
}
