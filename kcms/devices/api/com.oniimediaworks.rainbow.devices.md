# QML module com.oniimediaworks.rainbow.devices

Shared by Lavender and Lilac (tracker #1012 section 10). Backend: `com.oniimediaworks.rainbow.Devices1`, spec of
record in droidtop-agent `docs/dbus/DEVICES1.md`; the copy in `../dbus/` is checked against it in CI at the commit
in `../dbus/upstream-pin.txt`.

## DevicesClient (C++, QML_ELEMENT)
Properties (all follow `PropertiesChanged`; `changed()` is emitted after each re-read):
- `available: bool`: something owns the service's name. Creating a client asks for the properties, which starts
  the agent through D-Bus activation when it is installed.
- `state: string`: `disconnected` (not available), `loading`, `ready`, `read-failed`.
- `stateMessage: string`, `thisDevice: var` (`id`, `name`, `kind`, `fingerprint`), `paired: list`, `connected: list`
  (the paired entries whose `connection` is `connected`), `nearby: list`, `networkAcknowledged: bool`,
  `session: var`. Entries carry the keys DEVICES1.md lists; nested D-Bus containers arrive as plain maps and lists.
- `error: string`: the last call's error message; cleared when the next call starts.

Methods (asynchronous; the session id is taken from `session` for the session calls): `refresh()`, `rename(name)`,
`acknowledgeNetwork()`, `startPairing()`, `invite()`, `select(peer)`, `join(address, code)`, `accept()`, `reject()`,
`cancel()`, `retry()`, `forget(peer)`, `retryKdeConnect(peer)`, `loadGrants(peer)`, `setGrant(peer, grant, allowed)`,
`ring(peer)`, `sendFile(peer, url)`, `device(id): var` (synchronous lookup in `paired`).

Signals: `availableChanged()`, `changed()`, `errorChanged()`, `grantsLoaded(peer, grants)`, `done(method)`.

## QML types
- `Kinds` (singleton): `icon(kind)`, `label(kind)`, `groupCode(code)` ("482 913").
- `Fingerprint { value }`: the first 16 hex digits, tap for all of them.
- `DeviceRow { device; signal retryKdeConnect() }`: one paired device with its status line.
- `TileSheet { client }`: the quick setting's window of connected devices with Ring and Send a file.

## Consumers
- KCM `kcm_rainbow_devices` (`kcms/devices/ui`): screens A, B, C. Installed in `plasma/kcms/systemsettings` with
  form factors handset, tablet, desktop, so stock `plasma-settings`, System Settings and Lavender Settings list it.
- Quick setting `com.oniimediaworks.lilac.quicksetting.devices` (`quicksettings/devices`): screen D, installed for
  stock Plasma Mobile and, under `/usr/lib/lilac`, for the Lilac session.

Not here: the pairing notification (screen E) belongs to the agent, which is running when a pairing starts; it is
not built yet.
