/*
 *   SPDX-FileCopyrightText: 2026 Onii Mediaworks
 *
 *   SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

// Lavender Settings' Help and Report a Bug routes, in place of KHelpMenu (tracker #1017).
//
// KHelpMenu opened "help:/lavender-settings/", which no handbook answers, and its Report Bug dialog
// sent reports to bugs.kde.org under a product KDE does not have. Here:
//  - help:/ URLs (the handbook action and each page's Help button) open in KHelpCenter when it is
//    installed, as in KDE. Without it they open the same page on docs.kde.org, using the rules of
//    KDE's own help:/ handler; KDE's handler only does that for applications in the kde.org domain.
//  - The handbook is KDE System Settings' handbook: Lavender Settings has no handbook of its own.
//  - Report a Bug opens the Lavender Settings issue tracker (KAboutData::bugAddress) with the
//    versions filled in. "Report a Bug in the Current Page" is unchanged and still goes to the
//    page's own BugReportUrl (KDE's bug tracker for KDE's pages).

#include <QObject>
#include <QString>
#include <QUrl>

namespace LavenderHelp
{
// The handbook the Help action opens.
QUrl handbookUrl();

// The docs.kde.org page for a help:/ URL, or an invalid URL when there is none. localeName is
// QLocale::name(), for example "en_US".
QUrl docsUrl(const QUrl &helpUrl, const QString &localeName);

// The page that starts a new bug report. bugAddress is KAboutData::bugAddress(): a GitHub issues
// URL gets "/new" with the versions as the issue body, an e-mail address becomes a mailto: URL,
// any other URL is opened as it is.
QUrl bugReportUrl(const QString &bugAddress, const QString &appName, const QString &versionDetails);

// The versions put in a bug report: application, Qt, KDE Frameworks and operating system.
QString versionDetails();

// Handles help:/ URLs for the whole application. Install after the QApplication exists, so it
// replaces the handler KGuiAddons registers when it loads.
class UrlHandler : public QObject
{
    Q_OBJECT
public:
    explicit UrlHandler(QObject *parent = nullptr);
    ~UrlHandler() override;

    static void install(QObject *parent);

public Q_SLOTS:
    void openHelp(const QUrl &url) const;
};
}
