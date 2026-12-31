#!/bin/sh
# Installs onii-rainbow-devices beside stock Plasma Mobile and its settings app in a clean alpine:edge container.
# onii-rainbow-agent comes from droidtop-agent's CI and is not in this container, so that dependency is skipped.
set -eu
arch=$(apk --print-arch); dir=/w/out/$arch
cp "$dir"/*.rsa.pub /etc/apk/keys/
apk add --no-cache plasma-mobile plasma-settings kirigami kcmutils >/dev/null
# A virtual package stands in for the agent here; the real one is tested in droidtop-agent's CI.
apk add --no-cache -t onii-rainbow-agent dbus >/dev/null
echo "onii-rainbow-agent: a stand-in virtual package in this container, not the real agent"
# rainbow-ui (mytop-ui's Qt side) at the tag in packaging/rainbow-ui.ref, built by this workflow from mytop-ui's own APKBUILD.
cp /w/deps/"$arch"/*.rsa.pub /etc/apk/keys/
apk add --no-cache /w/deps/"$arch"/rainbow-ui-[0-9]*.apk
apk add --no-cache "$dir"/onii-rainbow-devices-[0-9]*.apk
apk info -L onii-rainbow-devices
for f in usr/lib/qt6/plugins/plasma/kcms/systemsettings/kcm_rainbow_devices.so \
         usr/share/plasma/quicksettings/com.oniimediaworks.lilac.quicksetting.devices/metadata.json \
         usr/share/plasma/quicksettings/com.oniimediaworks.lilac.quicksetting.devices/contents/ui/main.qml; do
    test -e "/$f" || { echo "missing /$f" >&2; exit 1; }
done
find /usr/lib/qt6/qml/com/oniimediaworks/rainbow/devices -name qmldir | grep -q . || { echo "QML module not installed" >&2; exit 1; }
# The shared module loads in a bare QML engine (no window system; i18n comes from the real hosts, so only
# functions without translated text are called here).
cat > /tmp/load.qml <<'QML'
import QtQuick
import com.oniimediaworks.rainbow.devices as Devices
Item { Component.onCompleted: {
    console.log("kinds:", Devices.Kinds.groupCode("482913"), Devices.Kinds.icon("phone"))
    // DeviceRow imports mytop-ui's module; a missing or broken rainbow-ui leaves it in Component.Error.
    const row = Qt.createComponent("com.oniimediaworks.rainbow.devices", "DeviceRow")
    console.log("devicerow:", row.status === Component.Ready ? "ready" : row.errorString())
    Qt.quit() } }
QML
apk add --no-cache qt6-qtdeclarative-dev >/dev/null
qml=$(command -v qml6 || command -v qml || find /usr/lib/qt6 -name qml -type f | head -1)
test -n "$qml" || { echo "no qml runtime found" >&2; exit 1; }
QT_QPA_PLATFORM=offscreen timeout 30 "$qml" /tmp/load.qml 2>&1 | tee /tmp/qml.log || true
grep -q 'kinds:' /tmp/qml.log || { echo "the QML module did not load" >&2; exit 1; }
grep -q 'devicerow: ready' /tmp/qml.log || { echo "DeviceRow did not load with rainbow-ui" >&2; exit 1; }
echo "installed beside stock plasma-mobile and plasma-settings"
