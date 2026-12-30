// SPDX-FileCopyrightText: 2026 Onii Mediaworks
// SPDX-License-Identifier: GPL-2.0-or-later

#include "systemdetails.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMap>
#include <QRegularExpression>
#include <QTextStream>
#include <limits>

namespace LavenderAbout
{
namespace
{
QString readText(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return {};
    }
    return QString::fromUtf8(file.readAll()).replace(QChar(u'\0'), QChar(u'\n')).trimmed();
}

QString firstText(const QStringList &paths)
{
    for (const QString &path : paths) {
        const QString value = readText(path);
        if (!value.isEmpty() && value != QStringLiteral("None") && value != QStringLiteral("To Be Filled By O.E.M.") && value != QStringLiteral("Default string")) {
            return value;
        }
    }
    return {};
}

QString processors(const QString &text)
{
    // The kernel reports one block per logical CPU on x86, and some ARM
    // kernels report the machine's CPU identity in a separate block.
    QMap<QString, int> counts;
    QString commonName;
    int unnamed = 0;
    for (const QString &block : text.split(QRegularExpression(QStringLiteral("\\n[ \\t]*\\n")))) {
        QString model;
        QString processorName;
        bool hasNumber = false;
        for (const QString &line : block.split(QChar(u'\n'))) {
            const qsizetype colon = line.indexOf(QChar(u':'));
            if (colon < 0) {
                continue;
            }
            const QString key = line.left(colon).trimmed();
            const QString value = line.mid(colon + 1).simplified();
            if (key == QStringLiteral("model name")) {
                model = value;
            } else if (key == QStringLiteral("processor")) {
                bool ok = false;
                value.toInt(&ok);
                hasNumber = ok;
            } else if (key == QStringLiteral("Processor")) {
                processorName = value;
            }
        }
        if (!processorName.isEmpty() && !hasNumber) {
            commonName = processorName;
        }
        if (hasNumber) {
            if (model.isEmpty() && processorName.isEmpty()) {
                ++unnamed;
            } else {
                ++counts[model.isEmpty() ? processorName : model];
            }
        }
    }
    if (unnamed && !commonName.isEmpty()) {
        counts[commonName] += unnamed;
        unnamed = 0;
    }
    QStringList descriptions;
    for (auto it = counts.cbegin(); it != counts.cend(); ++it) {
        descriptions.append(QStringLiteral("%1 × %2").arg(it.value()).arg(it.key()));
    }
    if (unnamed) {
        // A kernel that exposes no model name can still report the count.
        descriptions.append(QString::number(unnamed));
    }
    return descriptions.join(QStringLiteral(", "));
}

qint64 usableMemory(const QString &text)
{
    const QRegularExpression memTotal(QStringLiteral("^MemTotal:[ \t]+([0-9]+)[ \t]+kB[ \t]*$"), QRegularExpression::MultilineOption);
    const auto match = memTotal.match(text);
    bool ok = false;
    const qint64 kib = match.captured(1).toLongLong(&ok);
    return ok && kib > 0 && kib <= std::numeric_limits<qint64>::max() / 1024 ? kib * 1024 : 0;
}

QString pciDeviceName(const QString &pciIdsPath, QString vendor, QString product)
{
    vendor = vendor.remove(QStringLiteral("0x"), Qt::CaseInsensitive);
    product = product.remove(QStringLiteral("0x"), Qt::CaseInsensitive);
    const QRegularExpression validId(QStringLiteral("^[0-9a-fA-F]{4}$"));
    if (!validId.match(vendor).hasMatch() || !validId.match(product).hasMatch()) {
        return {};
    }
    QFile database(pciIdsPath);
    if (!database.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return {};
    }
    QTextStream input(&database);
    QString vendorName;
    while (!input.atEnd()) {
        const QString line = input.readLine();
        if (line.isEmpty() || line.startsWith(QChar(u'#'))) {
            continue;
        }
        if (!line.startsWith(QChar(u'\t'))) {
            if (!vendorName.isEmpty()) {
                break;
            }
            if (line.left(4).compare(vendor, Qt::CaseInsensitive) == 0 && line.size() > 4 && line.at(4).isSpace()) {
                vendorName = line.mid(4).trimmed();
            }
        } else if (!vendorName.isEmpty() && line.size() > 5 && line.mid(1, 4).compare(product, Qt::CaseInsensitive) == 0 && line.at(5).isSpace()) {
            return vendorName + QStringLiteral(" — ") + line.mid(5).trimmed();
        }
    }
    return {};
}

QStringList graphicsDevices(const QString &sysRoot, const QString &pciIdsPath)
{
    QStringList graphics;
    const QDir drm(sysRoot + QStringLiteral("/class/drm"));
    const QRegularExpression cardName(QStringLiteral("^card[0-9]+$"));
    for (const QString &card : drm.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        if (!cardName.match(card).hasMatch()) {
            continue;
        }
        const QString device = drm.filePath(card + QStringLiteral("/device"));
        const QString name = firstText({device + QStringLiteral("/product_name"), device + QStringLiteral("/of_node/compatible")});
        const QString vendor = readText(device + QStringLiteral("/vendor"));
        const QString product = readText(device + QStringLiteral("/device"));
        const QString driver = QFileInfo(device + QStringLiteral("/driver")).symLinkTarget().section(QChar(u'/'), -1);
        QString description = name;
        if (description.isEmpty() && !vendor.isEmpty() && !product.isEmpty()) {
            description = pciDeviceName(pciIdsPath, vendor, product);
            if (description.isEmpty()) {
                description = QStringLiteral("PCI %1:%2").arg(vendor, product);
            }
        }
        if (!driver.isEmpty()) {
            description = description.isEmpty() ? driver : description + QStringLiteral(" (%1)").arg(driver);
        }
        if (!description.isEmpty() && !graphics.contains(description)) {
            graphics.append(description);
        }
    }
    return graphics;
}
}

Hardware readHardware(const QString &procRoot, const QString &sysRoot, const QString &pciIdsPath)
{
    Hardware result;
    result.processors = processors(readText(procRoot + QStringLiteral("/cpuinfo")));
    result.usableMemoryBytes = usableMemory(readText(procRoot + QStringLiteral("/meminfo")));
    result.manufacturer = firstText({sysRoot + QStringLiteral("/class/dmi/id/sys_vendor"), sysRoot + QStringLiteral("/firmware/devicetree/base/vendor")});
    result.model = firstText({sysRoot + QStringLiteral("/class/dmi/id/product_name"), sysRoot + QStringLiteral("/firmware/devicetree/base/model")});
    result.graphics = graphicsDevices(sysRoot, pciIdsPath);
    return result;
}

QString graphicsPlatform(const QString &qtPlatform)
{
    if (qtPlatform.startsWith(QStringLiteral("wayland"), Qt::CaseInsensitive)) {
        return QStringLiteral("Wayland");
    }
    if (qtPlatform.startsWith(QStringLiteral("xcb"), Qt::CaseInsensitive)) {
        return QStringLiteral("X11");
    }
    return qtPlatform;
}
}
