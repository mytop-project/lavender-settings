// SPDX-FileCopyrightText: 2026 Onii Mediaworks
// SPDX-License-Identifier: GPL-2.0-or-later
//
// DevicesClient against a mock com.oniimediaworks.rainbow.Devices1 on the session bus (CI runs this under
// dbus-run-session): disconnected before the service exists, then its properties, lists, a session and errors.

#include "devicesclient.h"

#include <QDBusConnection>
#include <QDBusContext>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QSignalSpy>
#include <QTest>

using MapList = QList<QVariantMap>;
Q_DECLARE_METATYPE(MapList)

class MockDevices : public QObject, protected QDBusContext
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "com.oniimediaworks.rainbow.Devices1")
    Q_PROPERTY(QString State READ state)
    Q_PROPERTY(QString StateMessage READ stateMessage)
    Q_PROPERTY(QVariantMap ThisDevice READ thisDevice)
    Q_PROPERTY(MapList Paired READ paired)
    Q_PROPERTY(MapList Nearby READ nearby)
    Q_PROPERTY(bool NetworkAcknowledged READ networkAcknowledged)
    Q_PROPERTY(QVariantMap Session READ session)
public:
    QString state() const { return QStringLiteral("ready"); }
    QString stateMessage() const { return {}; }
    QVariantMap thisDevice() const { return {{QStringLiteral("name"), QStringLiteral("Phone")}, {QStringLiteral("kind"), QStringLiteral("phone")}}; }
    MapList paired() const
    {
        return {{{QStringLiteral("id"), QStringLiteral("aa")}, {QStringLiteral("name"), QStringLiteral("Laptop")},
                 {QStringLiteral("connection"), QStringLiteral("connected")}, {QStringLiteral("kdeconnect"), QStringLiteral("pending")}},
                {{QStringLiteral("id"), QStringLiteral("bb")}, {QStringLiteral("name"), QStringLiteral("Deck")},
                 {QStringLiteral("connection"), QStringLiteral("unreachable")}}};
    }
    MapList nearby() const { return {}; }
    bool networkAcknowledged() const { return m_ack; }
    QVariantMap session() const { return m_session; }

public Q_SLOTS:
    void AcknowledgeNetwork()
    {
        m_ack = true;
        changed();
    }
    QString StartPairing()
    {
        if (!m_ack) {
            sendErrorReply(QStringLiteral("com.oniimediaworks.rainbow.Devices1.Error.NetworkNotAcknowledged"), QStringLiteral("acknowledge first"));
            return {};
        }
        m_session = {{QStringLiteral("id"), QStringLiteral("s1")}, {QStringLiteral("step"), QStringLiteral("choose")}};
        changed();
        return QStringLiteral("s1");
    }

private:
    void changed()
    {
        auto msg = QDBusMessage::createSignal(QStringLiteral("/com/oniimediaworks/rainbow/Devices1"), QStringLiteral("org.freedesktop.DBus.Properties"),
                                              QStringLiteral("PropertiesChanged"));
        msg << QStringLiteral("com.oniimediaworks.rainbow.Devices1") << QVariantMap() << QStringList{QStringLiteral("Session")};
        QDBusConnection::sessionBus().send(msg);
    }
    bool m_ack = false;
    QVariantMap m_session;
};

class DevicesClientTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void flow()
    {
        qDBusRegisterMetaType<MapList>();
        DevicesClient client;
        QCOMPARE(client.state(), QStringLiteral("disconnected"));

        MockDevices mock;
        auto bus = QDBusConnection::sessionBus();
        QVERIFY(bus.registerObject(QStringLiteral("/com/oniimediaworks/rainbow/Devices1"), &mock,
                                   QDBusConnection::ExportAllSlots | QDBusConnection::ExportAllProperties));
        QVERIFY(bus.registerService(QStringLiteral("com.oniimediaworks.rainbow.Devices1")));

        QTRY_VERIFY(client.available());
        QTRY_COMPARE(client.state(), QStringLiteral("ready"));
        QCOMPARE(client.thisDevice().value(QStringLiteral("name")).toString(), QStringLiteral("Phone"));
        QCOMPARE(client.paired().size(), 2);
        QCOMPARE(client.paired().at(0).toMap().value(QStringLiteral("name")).toString(), QStringLiteral("Laptop"));
        QCOMPARE(client.connected().size(), 1);
        QCOMPARE(client.device(QStringLiteral("bb")).value(QStringLiteral("name")).toString(), QStringLiteral("Deck"));

        client.startPairing();
        QTRY_VERIFY(client.error().contains(QStringLiteral("acknowledge")));
        client.acknowledgeNetwork();
        QTRY_VERIFY(client.networkAcknowledged());
        client.startPairing();
        QTRY_COMPARE(client.session().value(QStringLiteral("step")).toString(), QStringLiteral("choose"));
        QVERIFY(client.error().isEmpty());

        bus.unregisterService(QStringLiteral("com.oniimediaworks.rainbow.Devices1"));
        QTRY_COMPARE(client.state(), QStringLiteral("disconnected"));
    }
};

QTEST_GUILESS_MAIN(DevicesClientTest)
#include "devicesclienttest.moc"
