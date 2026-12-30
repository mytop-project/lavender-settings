// SPDX-FileCopyrightText: 2026 Onii Mediaworks
// SPDX-License-Identifier: GPL-2.0-or-later

#include "systemdetails.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QtTest>

class SystemDetailsTest : public QObject
{
    Q_OBJECT

    static void writeFile(const QString &path, const QByteArray &data)
    {
        QVERIFY(QDir().mkpath(QFileInfo(path).absolutePath()));
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        QCOMPARE(file.write(data), data.size());
    }

private Q_SLOTS:
    void desktopHardware()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        const QString proc = root.filePath(QStringLiteral("proc"));
        const QString sys = root.filePath(QStringLiteral("sys"));
        writeFile(proc + QStringLiteral("/cpuinfo"), "processor : 0\nmodel name : CPU A\n\nprocessor : 1\nmodel name : CPU A\n\nprocessor : 2\nmodel name : CPU B\n");
        writeFile(proc + QStringLiteral("/meminfo"), "MemAvailable: 128 kB\nMemTotal: 8388608 kB\n");
        writeFile(sys + QStringLiteral("/class/dmi/id/sys_vendor"), "Device Maker\n");
        writeFile(sys + QStringLiteral("/class/dmi/id/product_name"), "Desktop\n");
        writeFile(sys + QStringLiteral("/class/dmi/id/product_serial"), "private serial\n");
        writeFile(sys + QStringLiteral("/class/drm/card0/device/vendor"), "0x1234\n");
        writeFile(sys + QStringLiteral("/class/drm/card0/device/device"), "0x5678\n");
        writeFile(sys + QStringLiteral("/class/drm/card0-HDMI-A-1/device/vendor"), "ignored");
        const auto data = LavenderAbout::readHardware(proc, sys);
        QCOMPARE(data.processors, QStringLiteral("2 × CPU A, 1 × CPU B"));
        QCOMPARE(data.usableMemoryBytes, 8589934592LL);
        QCOMPARE(data.manufacturer, QStringLiteral("Device Maker"));
        QCOMPARE(data.model, QStringLiteral("Desktop"));
        QCOMPARE(data.graphics, QStringList{QStringLiteral("PCI 0x1234:0x5678")});
        const QString ids = root.filePath(QStringLiteral("pci.ids"));
        writeFile(ids, "1111  Other vendor\n\t5678  Wrong GPU\n1234  GPU Maker\n\t1111  Other GPU\n\t5678  Actual GPU\n\t\t1111 2222  Subsystem\n4321  Other maker\n");
        const auto named = LavenderAbout::readHardware(proc, sys, ids);
        QCOMPARE(named.graphics, QStringList{QStringLiteral("GPU Maker — Actual GPU")});
    }

    void armAndMissing()
    {
        QTemporaryDir root;
        const QString proc = root.filePath(QStringLiteral("proc"));
        const QString sys = root.filePath(QStringLiteral("sys"));
        writeFile(proc + QStringLiteral("/cpuinfo"), "processor : 0\n\nprocessor : 1\n\nProcessor : ARM design\n");
        writeFile(proc + QStringLiteral("/meminfo"), "MemTotal: 9223372036854775807 kB\n");
        writeFile(sys + QStringLiteral("/firmware/devicetree/base/model"), QByteArray("Phone\0", 6));
        auto data = LavenderAbout::readHardware(proc, sys);
        QCOMPARE(data.processors, QStringLiteral("2 × ARM design"));
        QCOMPARE(data.usableMemoryBytes, 0LL);
        QCOMPARE(data.model, QStringLiteral("Phone"));
        QVERIFY(data.manufacturer.isEmpty());
        QVERIFY(data.graphics.isEmpty());
        data = LavenderAbout::readHardware(root.filePath(QStringLiteral("absent")), sys);
        QVERIFY(data.processors.isEmpty());
        QCOMPARE(data.usableMemoryBytes, 0LL);
    }

    void platforms()
    {
        QCOMPARE(LavenderAbout::graphicsPlatform(QStringLiteral("wayland-egl")), QStringLiteral("Wayland"));
        QCOMPARE(LavenderAbout::graphicsPlatform(QStringLiteral("xcb")), QStringLiteral("X11"));
        QCOMPARE(LavenderAbout::graphicsPlatform(QStringLiteral("offscreen")), QStringLiteral("offscreen"));
    }
};

QTEST_GUILESS_MAIN(SystemDetailsTest)
#include "systemdetailstest.moc"
