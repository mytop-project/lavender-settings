// SPDX-FileCopyrightText: 2026 Onii Mediaworks
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The Devices page (tracker #1012 section 9, screens A to C). The page itself is QML; this class only opens
// KDE Connect's own settings for a device, which a QML page cannot start.

#include <KPluginFactory>
#include <KQuickConfigModule>
#include <QProcess>
#include <QRegularExpression>

class DevicesKcm : public KQuickConfigModule
{
    Q_OBJECT
public:
    DevicesKcm(QObject *parent, const KPluginMetaData &data)
        : KQuickConfigModule(parent, data)
    {
        setButtons(NoAdditionalButton);
    }

    // KDE Connect's own per-device settings (its stock KCM), never a copy of them.
    Q_INVOKABLE bool openKdeConnect(const QString &deviceId)
    {
        static const QRegularExpression valid(QStringLiteral("^[A-Za-z0-9_]{1,128}$"));
        if (!valid.match(deviceId).hasMatch()) {
            return false;
        }
        return QProcess::startDetached(QStringLiteral("kcmshell6"), {QStringLiteral("kcm_kdeconnect"), QStringLiteral("--args"), deviceId});
    }
};

K_PLUGIN_CLASS_WITH_JSON(DevicesKcm, "kcm_rainbow_devices.json")

#include "devices_kcm.moc"
