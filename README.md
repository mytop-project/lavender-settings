# Lavender Settings

The native System Settings application for Onii Rainbow's Lavender desktop,
based on KDE System Settings 6.8.4. Upstream source and contributor notices are
retained. Initial upstream source: KDE Invent tag v6.8.4, commit
`df8b049f853e204631b17fb6f602a75c80e43bf7`.

Fedora 45 package: `onii-lavender-settings`. The executable is
`lavender-settings`; the launcher name is **Lavender Settings**. Its own
application identity, launcher, configuration file and D-Bus singleton allow
stock KDE System Settings to remain installed and runnable. The stock
same-version package supplies existing KDE settings metadata and translations.
The two processes still use the normal modules for compatible desktop settings;
separate application UI state does not imply every shared KDE setting is copied.

This is the application foundation. Native Lavender display and workload
controls are not implemented here yet. The application does not borrow the
compositor's private Wayland connection or acquire additional privileges.

Designated Fedora CI builds a side-by-side RPM, checks file ownership and starts
both applications in separate processes within a disposable display/session.
The CI artifact is not a claim of published package repository or tested
X13 hardware operation.
