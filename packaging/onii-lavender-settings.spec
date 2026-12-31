%{!?build_release:%global build_release 0}
Name:           onii-lavender-settings
Version:        6.8.4
Release:        0.1.%{build_release}.unstable%{?dist}
Summary:        Lavender Settings for the Onii Rainbow desktop
License:        BSD-2-Clause AND CC0-1.0 AND GPL-2.0-only AND GPL-2.0-or-later AND GPL-3.0-only AND LGPL-2.0-only AND LGPL-2.1-or-later AND (GPL-2.0-only OR GPL-3.0-only)
URL:            https://github.com/mytop-project/lavender-settings
Source0:        lavender-settings-%{version}.tar.gz

BuildRequires:  gcc-c++
BuildRequires:  cmake
BuildRequires:  ninja-build
BuildRequires:  desktop-file-utils
BuildRequires:  extra-cmake-modules
BuildRequires:  cmake(Qt6Widgets)
BuildRequires:  cmake(Qt6Quick)
BuildRequires:  cmake(Qt6Qml)
BuildRequires:  cmake(Qt6QuickWidgets)
BuildRequires:  cmake(KF6Auth)
BuildRequires:  cmake(KF6Crash)
BuildRequires:  cmake(KF6CoreAddons)
BuildRequires:  cmake(KF6ItemViews)
BuildRequires:  cmake(KF6ItemModels)
BuildRequires:  cmake(KF6KCMUtils)
BuildRequires:  cmake(KF6I18n)
BuildRequires:  cmake(KF6KIO)
BuildRequires:  cmake(KF6Service)
BuildRequires:  cmake(KF6IconThemes)
BuildRequires:  cmake(KF6WidgetsAddons)
BuildRequires:  cmake(KF6WindowSystem)
BuildRequires:  cmake(KF6XmlGui)
BuildRequires:  cmake(KF6DBusAddons)
BuildRequires:  cmake(KF6Config)
BuildRequires:  cmake(KF6GuiAddons)
BuildRequires:  cmake(KF6Kirigami)
BuildRequires:  cmake(KF6JobWidgets)
BuildRequires:  cmake(KF6Runner)
BuildRequires:  cmake(KF6ColorScheme)
BuildRequires:  cmake(PlasmaActivities)
# The About page's UI test in %check loads mytop-ui's QML module (tracker #1034).
BuildRequires:  rainbow-ui >= 0.7.3

Requires:       plasma-systemsettings = %{version}
Requires:       (qt6-qtbase >= 6.12 with qt6-qtbase < 6.13)
Requires:       (qt6-qtdeclarative >= 6.12 with qt6-qtdeclarative < 6.13)
# mytop-ui's Qt side: shared tokens and components (tracker #1034). Any 0.x minor from 0.7 keeps this API.
Requires:       (rainbow-ui >= 0.7.3 with rainbow-ui < 0.8)

%description
A separately installable KDE System Settings downstream for Lavender.
Adds the Lavender application alongside the stock application and reuses
its matching KDE categories and translations. Lavender's own pages (the
compositor-backed ones ported from KDE) install into a private plugin
directory that only Lavender Settings searches; when one is present, the
stock page it replaces is left out of Lavender Settings' sidebar.

%prep
%autosetup -n lavender-settings-%{version}

%build
%cmake -G Ninja -DBUILD_TESTING=ON -DKDE_INSTALL_USE_QT_SYS_PATHS=ON
%cmake_build

%install
%cmake_install
desktop-file-validate %{buildroot}%{_datadir}/applications/com.oniimediaworks.lavendersettings.desktop

%check
ctest --test-dir %{_vpath_builddir} --output-on-failure -R '^(lavenderabout(test|uitest)|menuproxymodeltest|lavenderhelptest|categoriespagetest)$'

%files
%license LICENSES/*
%doc README.md
%{_bindir}/lavender-settings
%{_bindir}/lavender-settings-launch
%{_datadir}/applications/com.oniimediaworks.lavendersettings.desktop
%{_datadir}/qlogging-categories6/lavender-settings.categories
%dir %{_libdir}/lavender-settings
%dir %{_libdir}/lavender-settings/plugins
%dir %{_libdir}/lavender-settings/plugins/plasma
%dir %{_libdir}/lavender-settings/plugins/plasma/kcms
%dir %{_libdir}/lavender-settings/plugins/plasma/kcms/systemsettings
%{_libdir}/lavender-settings/plugins/plasma/kcms/systemsettings/kcm_lavender_about.so
