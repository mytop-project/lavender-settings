// SPDX-FileCopyrightText: 2026 Onii Mediaworks
// SPDX-License-Identifier: GPL-2.0-or-later

#include "systemdetails.h"

#include <KPluginFactory>
#include <KQuickConfigModule>

#include <QClipboard>
#include <QGuiApplication>
#include <QFileInfo>
#include <QLocale>
#include <QSysInfo>
#include <QThread>
#include <QVariantList>

class LavenderAboutKcm : public KQuickConfigModule
{
    Q_OBJECT
    Q_PROPERTY(QVariantList software READ software CONSTANT)
    Q_PROPERTY(QVariantList hardware READ hardware CONSTANT)

public:
    LavenderAboutKcm(QObject *parent, const KPluginMetaData &metaData)
        : KQuickConfigModule(parent, metaData)
    {
        setButtons(NoAdditionalButton);
        QString pciIds;
        for (const QString &path : {QStringLiteral("/usr/share/hwdata/pci.ids"), QStringLiteral("/usr/share/misc/pci.ids"), QStringLiteral("/usr/share/pci.ids")}) {
            if (QFileInfo(path).isReadable()) {
                pciIds = path;
                break;
            }
        }
        const auto details = LavenderAbout::readHardware(QStringLiteral("/proc"), QStringLiteral("/sys"), pciIds);
        add(m_software, tr("Operating system"), QSysInfo::prettyProductName());
        add(m_software, tr("Lavender Settings version"), QStringLiteral(LAVENDER_SETTINGS_VERSION));
        add(m_software, tr("Qt version"), QString::fromLatin1(qVersion()));
        add(m_software, tr("Kernel"), QSysInfo::kernelType() + QChar(u' ') + QSysInfo::kernelVersion());
        add(m_software, tr("Architecture"), QSysInfo::currentCpuArchitecture());
        add(m_software, tr("Graphics platform"), LavenderAbout::graphicsPlatform(QGuiApplication::platformName()));
        add(m_hardware, tr("Processors"), details.processors.isEmpty() && QThread::idealThreadCount() > 0
                ? tr("%1 logical processors").arg(QThread::idealThreadCount()) : details.processors);
        add(m_hardware, tr("Usable memory"), details.usableMemoryBytes > 0
                ? QLocale().formattedDataSize(details.usableMemoryBytes, 1, QLocale::DataSizeIecFormat) : QString());
        add(m_hardware, tr("Graphics devices"), details.graphics.join(QChar(u'\n')));
        add(m_hardware, tr("Manufacturer"), details.manufacturer);
        add(m_hardware, tr("Model"), details.model);
    }

    QVariantList software() const { return m_software; }
    QVariantList hardware() const { return m_hardware; }

    Q_INVOKABLE void copyDetails() const
    {
        QStringList lines{tr("Software")};
        for (const auto &entry : m_software) {
            const auto row = entry.toMap();
            lines.append(row.value(QStringLiteral("label")).toString() + QStringLiteral(": ") + row.value(QStringLiteral("value")).toString());
        }
        lines.append(QString());
        lines.append(tr("Hardware"));
        for (const auto &entry : m_hardware) {
            const auto row = entry.toMap();
            lines.append(row.value(QStringLiteral("label")).toString() + QStringLiteral(": ") + row.value(QStringLiteral("value")).toString());
        }
        QGuiApplication::clipboard()->setText(lines.join(QChar(u'\n')));
    }

private:
    void add(QVariantList &rows, const QString &label, const QString &value)
    {
        rows.append(QVariantMap{{QStringLiteral("label"), label}, {QStringLiteral("value"), value.isEmpty() ? tr("Not available") : value}});
    }
    QVariantList m_software;
    QVariantList m_hardware;
};

K_PLUGIN_CLASS_WITH_JSON(LavenderAboutKcm, "kcm_lavender_about.json")

#include "about_kcm.moc"
