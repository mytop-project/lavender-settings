/*
 *   SPDX-FileCopyrightText: 2026 Onii Mediaworks
 *   SPDX-FileCopyrightText: 2013 Aleix Pol Gonzalez <aleixpol@blue-systems.com>
 *
 *   SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "lavenderhelp.h"

#include "systemsettings_app_debug.h"

#include <QDesktopServices>
#include <QLocale>
#include <QProcess>
#include <QStandardPaths>
#include <QSysInfo>
#include <QUrlQuery>

#include <KAboutData>
#include <KLocalizedString>
#include <kcoreaddons.h>

namespace LavenderHelp
{
namespace
{
// The page a bare "help:/" stands for in Lavender Settings.
constexpr QLatin1String handbookPath("/systemsettings/index.html");
}

QUrl handbookUrl()
{
    return QUrl(QLatin1String("help:") + handbookPath);
}

QUrl docsUrl(const QUrl &helpUrl, const QString &localeName)
{
    if (helpUrl.scheme() != QLatin1String("help")) {
        return {};
    }

    // These rules follow KDE's own help:/ handler (KGuiAddons, kurlhandler_p.cpp), which applies them
    // only to applications in the kde.org domain. Lavender Settings is System Settings downstream, so the
    // KCM case that handler keeps for "systemsettings" applies here too.
    QString path = helpUrl.path();
    if (path.isEmpty() || path == QLatin1String("/")) {
        path = handbookPath;
    }
    // KHelpClient::invokeHelp() passes the anchor as an "anchor" query item.
    const QString fragment = helpUrl.hasFragment() ? helpUrl.fragment() : QUrlQuery(helpUrl).queryItemValue(QStringLiteral("anchor"));
    // The C locale has no handbook of its own; docs.kde.org's English one stands for it.
    const QString language = localeName.isEmpty() || localeName == QLatin1String("C") ? QStringLiteral("en") : localeName;
    const QString common = QLatin1String("https://docs.kde.org/index.php?branch=stable5&language=") + language;

    if (path.startsWith(QLatin1String("/kcontrol/"))) {
        // "/kcontrol/fonts/index.html" becomes "&application=kcontrol/fonts&path=index.html".
        QString kcmName = path.mid(1);
        const int index = kcmName.indexOf(QLatin1String("/index.html"));
        if (index > 0) {
            kcmName.truncate(index);
        }
        QString tail = QStringLiteral("index.html");
        if (!fragment.isEmpty()) {
            tail += QLatin1Char('#') + fragment;
        }
        return QUrl(common + QLatin1String("&application=") + kcmName + QLatin1String("&path=") + tail);
    }

    // The first path component is the document name: "/okular/configure.html".
    const int docNameEnd = path.indexOf(QLatin1Char('/'), 1);
    if (!path.startsWith(QLatin1Char('/')) || docNameEnd <= 1) {
        return {};
    }
    const QString docName = path.mid(1, docNameEnd - 1);
    path.remove(0, docNameEnd + 1);
    if (path.isEmpty()) {
        path = QStringLiteral("index.html");
    }
    if (!fragment.isEmpty()) {
        if (path == QLatin1String("index.html")) {
            // "help:/kinfocenter/index.html#kcm_memory" is the page kinfocenter/kcm_memory.html.
            path = fragment + QLatin1String(".html");
        } else {
            path += QLatin1Char('#') + fragment;
        }
    }
    return QUrl(common + QLatin1String("&application=") + docName + QLatin1String("&path=") + path);
}

QUrl bugReportUrl(const QString &bugAddress, const QString &appName, const QString &versionDetails)
{
    const QString body = versionDetails + QLatin1String("\n\nWhat happened, and what did you expect?\n");
    if (bugAddress.isEmpty()) {
        return {};
    }
    const QUrl address(bugAddress);
    if (address.scheme().isEmpty() && bugAddress.contains(QLatin1Char('@'))) {
        QUrl mail;
        mail.setScheme(QStringLiteral("mailto"));
        mail.setPath(bugAddress);
        QUrlQuery query;
        query.addQueryItem(QStringLiteral("subject"), appName);
        query.addQueryItem(QStringLiteral("body"), body);
        mail.setQuery(query);
        return mail;
    }
    if (address.scheme() == QLatin1String("https") && address.host() == QLatin1String("github.com") && address.path().endsWith(QLatin1String("/issues"))) {
        QUrl url(address);
        url.setPath(address.path() + QLatin1String("/new"));
        QUrlQuery query;
        query.addQueryItem(QStringLiteral("body"), body);
        url.setQuery(query);
        return url;
    }
    return address.isValid() && !address.scheme().isEmpty() ? address : QUrl();
}

QString versionDetails()
{
    const KAboutData about = KAboutData::applicationData();
    return QStringList{
        about.displayName() + QLatin1Char(' ') + about.version(),
        QLatin1String("Qt ") + QLatin1String(qVersion()),
        QLatin1String("KDE Frameworks ") + KCoreAddons::versionString(),
        QLatin1String("Operating system: ") + QSysInfo::prettyProductName(),
    }
        .join(QLatin1Char('\n'));
}

UrlHandler::UrlHandler(QObject *parent)
    : QObject(parent)
{
}

UrlHandler::~UrlHandler()
{
    QDesktopServices::unsetUrlHandler(QStringLiteral("help"));
}

void UrlHandler::install(QObject *parent)
{
    QDesktopServices::setUrlHandler(QStringLiteral("help"), new UrlHandler(parent), "openHelp");
}

void UrlHandler::openHelp(const QUrl &url) const
{
    QUrl helpUrl(url);
    if (helpUrl.path().isEmpty() || helpUrl.path() == QLatin1String("/")) {
        helpUrl = handbookUrl();
    }

    // As in KDE: the handbook viewer when it is installed.
    const QString helpCenter = QStandardPaths::findExecutable(QStringLiteral("khelpcenter"));
    if (!helpCenter.isEmpty()) {
        qCDebug(SYSTEMSETTINGS_APP_LOG) << "Opening" << helpUrl << "in" << helpCenter;
        QProcess::startDetached(helpCenter, {helpUrl.toString()});
        return;
    }

    const QUrl online = docsUrl(helpUrl, QLocale().name());
    if (!online.isValid()) {
        qCWarning(SYSTEMSETTINGS_APP_LOG) << "No handbook page for" << helpUrl;
        return;
    }
    qCDebug(SYSTEMSETTINGS_APP_LOG) << "Opening" << helpUrl << "as" << online;
    QDesktopServices::openUrl(online);
}
}

#include "moc_lavenderhelp.cpp"
