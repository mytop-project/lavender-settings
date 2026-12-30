/*
 *   SPDX-FileCopyrightText: 2026 Onii Mediaworks
 *
 *   SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

// Lavender Settings' own pages (tracker #1014).
//
// Pages whose backend is the Carabiner compositor are ported from KDE and installed only in
// Lavender Settings' private plugin directory (LAVENDER_SETTINGS_PLUGIN_DIR), so stock System
// Settings never lists a page that cannot work there. When a Lavender page is installed, the
// stock page it replaces is left out of Lavender Settings' sidebar, and a request to open the
// stock page opens the Lavender one. Stock System Settings and kcmshell6 are not affected.

#include <KPluginMetaData>

#include <QCoreApplication>
#include <QList>
#include <QString>

#include <algorithm>
#include <iterator>

struct LavenderPage {
    const char *stock; // plugin id of the stock KDE page
    const char *lavender; // plugin id of the Lavender page that replaces it
};

// One row per ported page, in the order of settings-pages-port.md section 2.
inline constexpr LavenderPage lavenderPages[] = {
    {"kcm_kscreen", "kcm_lavender_display"},
    {"kcm_about-distro", "kcm_lavender_about"},
};

inline void addLavenderPluginDirectory()
{
    QCoreApplication::addLibraryPath(QStringLiteral(LAVENDER_SETTINGS_PLUGIN_DIR));
}

inline bool lavenderPageInstalled(const QString &pluginId)
{
    return KPluginMetaData::findPluginById(QStringLiteral("plasma/kcms/systemsettings"), pluginId).isValid();
}

// The page to open for a page id given on the command line or by the compositor.
inline QString lavenderPageFor(const QString &pluginId)
{
    for (const LavenderPage &page : lavenderPages) {
        if (pluginId == QLatin1String(page.stock) && lavenderPageInstalled(QLatin1String(page.lavender))) {
            return QLatin1String(page.lavender);
        }
    }
    return pluginId;
}

// Drops each stock page whose Lavender replacement is in the list.
inline QList<KPluginMetaData> withLavenderPages(QList<KPluginMetaData> modules)
{
    const auto present = [&modules](const char *id) {
        return std::any_of(modules.cbegin(), modules.cend(), [id](const KPluginMetaData &m) {
            return m.pluginId() == QLatin1String(id);
        });
    };
    for (const LavenderPage &page : lavenderPages) {
        if (!present(page.lavender)) {
            continue;
        }
        modules.erase(std::remove_if(modules.begin(), modules.end(),
                                     [&page](const KPluginMetaData &m) {
                                         return m.pluginId() == QLatin1String(page.stock);
                                     }),
                      modules.end());
    }
    return modules;
}
