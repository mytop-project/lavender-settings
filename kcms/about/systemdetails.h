// SPDX-FileCopyrightText: 2026 Onii Mediaworks
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QString>
#include <QStringList>

namespace LavenderAbout
{
struct Hardware {
    QString processors;
    qint64 usableMemoryBytes = 0;
    QString manufacturer;
    QString model;
    QStringList graphics;
};

// Read only unprivileged kernel information. Roots are injectable for native tests.
Hardware readHardware(const QString &procRoot, const QString &sysRoot, const QString &pciIdsPath = {});
QString graphicsPlatform(const QString &qtPlatform);
}
