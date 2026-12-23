// SPDX-FileCopyrightText: 2026 Onii Mediaworks
// SPDX-License-Identifier: GPL-2.0-or-later

#include "devicesclient.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusVariant>
#include <QUrl>

namespace
{
const QString Service = QStringLiteral("com.oniimediaworks.rainbow.Devices1");
const QString Path = QStringLiteral("/com/oniimediaworks/rainbow/Devices1");
const QString Interface = QStringLiteral("com.oniimediaworks.rainbow.Devices1");
const QString Properties = QStringLiteral("org.freedesktop.DBus.Properties");
}

DevicesClient::DevicesClient(QObject *parent)
    : QObject(parent)
    , m_watcher(Service, QDBusConnection::sessionBus(), QDBusServiceWatcher::WatchForOwnerChange)
{
    auto bus = QDBusConnection::sessionBus();
    bus.connect(Service, Path, Properties, QStringLiteral("PropertiesChanged"), this,
                SLOT(onPropertiesChanged(QString, QVariantMap, QStringList)));
    connect(&m_watcher, &QDBusServiceWatcher::serviceOwnerChanged, this, [this](const QString &, const QString &, const QString &owner) {
        m_available = !owner.isEmpty();
        Q_EMIT availableChanged();
        if (m_available) {
            readAll();
        } else {
            m_props.clear();
            Q_EMIT changed();
        }
    });
    // Asking for the properties starts the agent through D-Bus activation when it is installed but not running.
    readAll();
}

QString DevicesClient::state() const
{
    if (!m_available) {
        return QStringLiteral("disconnected");
    }
    const QString s = m_props.value(QStringLiteral("State")).toString();
    return s.isEmpty() ? QStringLiteral("loading") : s;
}

QVariantList DevicesClient::connected() const
{
    QVariantList out;
    const auto list = paired();
    for (const QVariant &d : list) {
        if (d.toMap().value(QStringLiteral("connection")).toString() == QLatin1String("connected")) {
            out << d;
        }
    }
    return out;
}

QVariantMap DevicesClient::device(const QString &id) const
{
    const auto list = paired();
    for (const QVariant &d : list) {
        if (d.toMap().value(QStringLiteral("id")).toString() == id) {
            return d.toMap();
        }
    }
    return {};
}

namespace
{
// Reads the value at the argument's current position, whatever its D-Bus type, into plain QVariant containers.
QVariant readValue(const QDBusArgument &arg)
{
    switch (arg.currentType()) {
    case QDBusArgument::MapType: {
        QVariantMap map;
        arg.beginMap();
        while (!arg.atEnd()) {
            arg.beginMapEntry();
            QString key;
            arg >> key;
            map.insert(key, readValue(arg));
            arg.endMapEntry();
        }
        arg.endMap();
        return map;
    }
    case QDBusArgument::ArrayType: {
        QVariantList list;
        arg.beginArray();
        while (!arg.atEnd()) {
            list << readValue(arg);
        }
        arg.endArray();
        return list;
    }
    case QDBusArgument::VariantType: {
        QDBusVariant v;
        arg >> v;
        return DevicesClient::plain(v.variant());
    }
    default:
        return DevicesClient::plain(arg.asVariant());
    }
}
}

QVariant DevicesClient::plain(const QVariant &value)
{
    if (value.userType() == qMetaTypeId<QDBusVariant>()) {
        return plain(value.value<QDBusVariant>().variant());
    }
    if (value.userType() == qMetaTypeId<QDBusArgument>()) {
        return readValue(value.value<QDBusArgument>());
    }
    if (value.userType() == QMetaType::QVariantMap) {
        QVariantMap out;
        const QVariantMap in = value.toMap();
        for (auto it = in.constBegin(); it != in.constEnd(); ++it) {
            out.insert(it.key(), plain(it.value()));
        }
        return out;
    }
    if (value.userType() == QMetaType::QVariantList) {
        QVariantList out;
        const QVariantList in = value.toList();
        for (const QVariant &v : in) {
            out << plain(v);
        }
        return out;
    }
    return value;
}

void DevicesClient::readAll()
{
    auto msg = QDBusMessage::createMethodCall(Service, Path, Properties, QStringLiteral("GetAll"));
    msg << Interface;
    auto *w = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(msg), this);
    connect(w, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        const QDBusMessage reply = w->reply();
        if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().isEmpty()) {
            return;
        }
        if (!m_available) {
            m_available = true;
            Q_EMIT availableChanged();
        }
        const QVariantMap all = plain(reply.arguments().constFirst()).toMap();
        for (auto it = all.constBegin(); it != all.constEnd(); ++it) {
            m_props.insert(it.key(), plain(it.value()));
        }
        Q_EMIT changed();
    });
}

void DevicesClient::onPropertiesChanged(const QString &interface, const QVariantMap &changedProps, const QStringList &invalidated)
{
    if (interface != Interface) {
        return;
    }
    for (auto it = changedProps.constBegin(); it != changedProps.constEnd(); ++it) {
        m_props.insert(it.key(), plain(it.value()));
    }
    if (!invalidated.isEmpty()) {
        readAll();
    } else {
        Q_EMIT changed();
    }
}

void DevicesClient::setError(const QString &message)
{
    if (m_error != message) {
        m_error = message;
        Q_EMIT errorChanged();
    }
}

void DevicesClient::call(const QString &method, const QVariantList &args)
{
    setError(QString());
    auto msg = QDBusMessage::createMethodCall(Service, Path, Interface, method);
    msg.setArguments(args);
    auto *w = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(msg), this);
    connect(w, &QDBusPendingCallWatcher::finished, this, [this, method](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        const QDBusMessage reply = w->reply();
        if (reply.type() == QDBusMessage::ErrorMessage) {
            setError(reply.errorMessage());
            return;
        }
        if (method == QLatin1String("GetGrants") && !reply.arguments().isEmpty()) {
            // The peer is the call's only argument; it is echoed back with the grants.
            Q_EMIT grantsLoaded(w->property("peer").toString(), plain(reply.arguments().constFirst()).toMap());
        }
        Q_EMIT done(method);
    });
    if (method == QLatin1String("GetGrants") && !args.isEmpty()) {
        w->setProperty("peer", args.constFirst());
    }
}

void DevicesClient::refresh()
{
    call(QStringLiteral("Refresh"));
}

void DevicesClient::rename(const QString &name)
{
    call(QStringLiteral("Rename"), {name});
}

void DevicesClient::acknowledgeNetwork()
{
    call(QStringLiteral("AcknowledgeNetwork"));
}

void DevicesClient::startPairing()
{
    call(QStringLiteral("StartPairing"));
}

void DevicesClient::invite()
{
    call(QStringLiteral("Invite"), {sessionId()});
}

void DevicesClient::select(const QString &peer)
{
    call(QStringLiteral("Select"), {sessionId(), peer});
}

void DevicesClient::join(const QString &address, const QString &code)
{
    call(QStringLiteral("Join"), {sessionId(), address.trimmed(), code.trimmed()});
}

void DevicesClient::accept()
{
    call(QStringLiteral("Accept"), {sessionId()});
}

void DevicesClient::reject()
{
    call(QStringLiteral("Reject"), {sessionId()});
}

void DevicesClient::cancel()
{
    call(QStringLiteral("Cancel"), {sessionId()});
}

void DevicesClient::retry()
{
    call(QStringLiteral("Retry"), {sessionId()});
}

void DevicesClient::forget(const QString &peer)
{
    call(QStringLiteral("Forget"), {peer});
}

void DevicesClient::retryKdeConnect(const QString &peer)
{
    call(QStringLiteral("RetryKdeConnect"), {peer});
}

void DevicesClient::loadGrants(const QString &peer)
{
    call(QStringLiteral("GetGrants"), {peer});
}

void DevicesClient::setGrant(const QString &peer, const QString &grant, bool allowed)
{
    call(QStringLiteral("SetGrant"), {peer, grant, allowed});
}

void DevicesClient::ring(const QString &peer)
{
    call(QStringLiteral("Ring"), {peer});
}

void DevicesClient::sendFile(const QString &peer, const QUrl &file)
{
    call(QStringLiteral("SendFile"), {peer, file.toString()});
}

#include "moc_devicesclient.cpp"
