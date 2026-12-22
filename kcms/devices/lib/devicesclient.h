// SPDX-FileCopyrightText: 2026 Onii Mediaworks
// SPDX-License-Identifier: GPL-2.0-or-later
//
// DevicesClient: the Devices page's view of com.oniimediaworks.rainbow.Devices1 (spec of record:
// droidtop-agent docs/dbus/DEVICES1.md). Every call is asynchronous; properties follow PropertiesChanged.

#pragma once

#include <QDBusServiceWatcher>
#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <qqmlregistration.h>

class DevicesClient : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    // False while nothing owns the service's name (the agent is not running): the page shows "disconnected".
    Q_PROPERTY(bool available READ available NOTIFY availableChanged)
    Q_PROPERTY(QString state READ state NOTIFY changed)
    Q_PROPERTY(QString stateMessage READ stateMessage NOTIFY changed)
    Q_PROPERTY(QVariantMap thisDevice READ thisDevice NOTIFY changed)
    Q_PROPERTY(QVariantList paired READ paired NOTIFY changed)
    Q_PROPERTY(QVariantList connected READ connected NOTIFY changed)
    Q_PROPERTY(QVariantList nearby READ nearby NOTIFY changed)
    Q_PROPERTY(bool networkAcknowledged READ networkAcknowledged NOTIFY changed)
    Q_PROPERTY(QVariantMap session READ session NOTIFY changed)
    // The last call's error in one sentence, cleared by the next call.
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)

public:
    explicit DevicesClient(QObject *parent = nullptr);

    bool available() const { return m_available; }
    QString state() const;
    QString stateMessage() const { return m_props.value(QStringLiteral("StateMessage")).toString(); }
    QVariantMap thisDevice() const { return m_props.value(QStringLiteral("ThisDevice")).toMap(); }
    QVariantList paired() const { return m_props.value(QStringLiteral("Paired")).toList(); }
    QVariantList connected() const;
    QVariantList nearby() const { return m_props.value(QStringLiteral("Nearby")).toList(); }
    bool networkAcknowledged() const { return m_props.value(QStringLiteral("NetworkAcknowledged")).toBool(); }
    QVariantMap session() const { return m_props.value(QStringLiteral("Session")).toMap(); }
    QString error() const { return m_error; }

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void rename(const QString &name);
    Q_INVOKABLE void acknowledgeNetwork();
    Q_INVOKABLE void startPairing();
    Q_INVOKABLE void invite();
    Q_INVOKABLE void select(const QString &peer);
    Q_INVOKABLE void join(const QString &address, const QString &code);
    Q_INVOKABLE void accept();
    Q_INVOKABLE void reject();
    Q_INVOKABLE void cancel();
    Q_INVOKABLE void retry();
    Q_INVOKABLE void forget(const QString &peer);
    Q_INVOKABLE void retryKdeConnect(const QString &peer);
    Q_INVOKABLE void loadGrants(const QString &peer);
    Q_INVOKABLE void setGrant(const QString &peer, const QString &grant, bool allowed);
    Q_INVOKABLE void ring(const QString &peer);
    Q_INVOKABLE void sendFile(const QString &peer, const QUrl &file);
    // The paired device with this id, or an empty map.
    Q_INVOKABLE QVariantMap device(const QString &id) const;

    // Turns D-Bus containers (QDBusArgument, QDBusVariant) into plain QVariantMap / QVariantList.
    static QVariant plain(const QVariant &value);

Q_SIGNALS:
    void availableChanged();
    void changed();
    void errorChanged();
    void grantsLoaded(const QString &peer, const QVariantMap &grants);
    // A call finished without error; `method` is its D-Bus name.
    void done(const QString &method);

private Q_SLOTS:
    void onPropertiesChanged(const QString &interface, const QVariantMap &changed, const QStringList &invalidated);

private:
    void readAll();
    void call(const QString &method, const QVariantList &args = {});
    void setError(const QString &message);
    QString sessionId() const { return session().value(QStringLiteral("id")).toString(); }

    QDBusServiceWatcher m_watcher;
    QVariantMap m_props;
    bool m_available = false;
    QString m_error;
};
