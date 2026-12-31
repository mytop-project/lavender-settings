// SPDX-FileCopyrightText: 2026 Onii Mediaworks
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Lavender Settings' native Help and Report a Bug routes (lavenderhelp.h): which page each help:/
// URL opens without KHelpCenter, which page starts a bug report, and that the application-wide
// help:/ handler is the Lavender one.

#include "lavenderhelp.h"

#include <QDesktopServices>
#include <QGuiApplication>
#include <QRegularExpression>
#include <QTest>
#include <QUrlQuery>

#include <KAboutData>

class LavenderHelpTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void handbook()
    {
        QCOMPARE(LavenderHelp::handbookUrl(), QUrl(QStringLiteral("help:/systemsettings/index.html")));
    }

    void docs_data()
    {
        QTest::addColumn<QString>("help");
        QTest::addColumn<QString>("locale");
        QTest::addColumn<QString>("expected");

        const QString common = QStringLiteral("https://docs.kde.org/index.php?branch=stable5&language=");
        QTest::newRow("handbook") << QStringLiteral("help:/systemsettings/index.html") << QStringLiteral("en_US")
                                  << common + QStringLiteral("en_US&application=systemsettings&path=index.html");
        QTest::newRow("bare help:/ is the handbook") << QStringLiteral("help:/") << QStringLiteral("de_DE")
                                                     << common + QStringLiteral("de_DE&application=systemsettings&path=index.html");
        QTest::newRow("C locale reads English") << QStringLiteral("help:/systemsettings/index.html") << QStringLiteral("C")
                                                << common + QStringLiteral("en&application=systemsettings&path=index.html");
        QTest::newRow("page help") << QStringLiteral("help:/kcontrol/fonts/index.html") << QStringLiteral("en_US")
                                   << common + QStringLiteral("en_US&application=kcontrol/fonts&path=index.html");
        QTest::newRow("page help with a section") << QStringLiteral("help:/kcontrol/powerdevil/index.html#advanced-settings") << QStringLiteral("fr_FR")
                                                  << common + QStringLiteral("fr_FR&application=kcontrol/powerdevil&path=index.html#advanced-settings");
        QTest::newRow("index anchor is its own page") << QStringLiteral("help:/kinfocenter/index.html#kcm_memory") << QStringLiteral("en_US")
                                                      << common + QStringLiteral("en_US&application=kinfocenter&path=kcm_memory.html");
        QTest::newRow("anchor on another page") << QStringLiteral("help:/okular/signatures.html#adding") << QStringLiteral("en_US")
                                                << common + QStringLiteral("en_US&application=okular&path=signatures.html#adding");
        QTest::newRow("document folder alone") << QStringLiteral("help:/khelpcenter/") << QStringLiteral("en_US")
                                               << common + QStringLiteral("en_US&application=khelpcenter&path=index.html");
        QTest::newRow("no document name") << QStringLiteral("help:/index.html") << QStringLiteral("en_US") << QString();
        QTest::newRow("not a help URL") << QStringLiteral("https://example.org/a/b.html") << QStringLiteral("en_US") << QString();
    }

    void docs()
    {
        QFETCH(QString, help);
        QFETCH(QString, locale);
        QFETCH(QString, expected);
        const QUrl url = LavenderHelp::docsUrl(QUrl(help), locale);
        if (expected.isEmpty()) {
            QVERIFY2(!url.isValid() || url.isEmpty(), qPrintable(url.toString()));
        } else {
            QCOMPARE(url, QUrl(expected));
        }
    }

    void anchorQueryItem()
    {
        // KHelpClient::invokeHelp() can pass the anchor as a query item.
        QUrl help(QStringLiteral("help:/okular/configure.html"));
        QUrlQuery query;
        query.addQueryItem(QStringLiteral("anchor"), QStringLiteral("general"));
        help.setQuery(query);
        QCOMPARE(LavenderHelp::docsUrl(help, QStringLiteral("en_US")),
                 QUrl(QStringLiteral("https://docs.kde.org/index.php?branch=stable5&language=en_US&application=okular&path=configure.html#general")));
    }

    void githubBugReport()
    {
        const QString details = QStringLiteral("Lavender Settings 6.8.4\nQt 6.12.0\nKDE Frameworks 6.30.0\nOperating system: Synthetic OS 1 (a&b #2)");
        const QUrl url = LavenderHelp::bugReportUrl(QStringLiteral("https://github.com/example/settings/issues"), QStringLiteral("Lavender Settings"), details);
        QCOMPARE(url.scheme(), QStringLiteral("https"));
        QCOMPARE(url.host(), QStringLiteral("github.com"));
        QCOMPARE(url.path(), QStringLiteral("/example/settings/issues/new"));
        QVERIFY(!url.hasFragment());
        const QString body = QUrlQuery(url).queryItemValue(QStringLiteral("body"), QUrl::FullyDecoded);
        QVERIFY2(body.startsWith(details + QLatin1Char('\n')), qPrintable(body));
        // The encoded form survives a round trip through a browser's address bar.
        QCOMPARE(QUrlQuery(QUrl(url.toString(QUrl::FullyEncoded))).queryItemValue(QStringLiteral("body"), QUrl::FullyDecoded), body);
    }

    void mailBugReport()
    {
        const QUrl url = LavenderHelp::bugReportUrl(QStringLiteral("bugs@example.org"), QStringLiteral("Lavender Settings"), QStringLiteral("v1"));
        QCOMPARE(url.scheme(), QStringLiteral("mailto"));
        QCOMPARE(url.path(), QStringLiteral("bugs@example.org"));
        QCOMPARE(QUrlQuery(url).queryItemValue(QStringLiteral("subject"), QUrl::FullyDecoded), QStringLiteral("Lavender Settings"));
        QVERIFY(QUrlQuery(url).queryItemValue(QStringLiteral("body"), QUrl::FullyDecoded).startsWith(QStringLiteral("v1\n")));
    }

    void otherBugReport()
    {
        QCOMPARE(LavenderHelp::bugReportUrl(QStringLiteral("https://bugs.example.org/new"), QStringLiteral("X"), QStringLiteral("v1")),
                 QUrl(QStringLiteral("https://bugs.example.org/new")));
        QVERIFY(LavenderHelp::bugReportUrl(QString(), QStringLiteral("X"), QStringLiteral("v1")).isEmpty());
        QVERIFY(LavenderHelp::bugReportUrl(QStringLiteral("not an address"), QStringLiteral("X"), QStringLiteral("v1")).isEmpty());
    }

    void versionDetails()
    {
        KAboutData about(QStringLiteral("lavender-settings-test"), QStringLiteral("Lavender Settings"), QStringLiteral("6.8.4"));
        KAboutData::setApplicationData(about);
        const QStringList lines = LavenderHelp::versionDetails().split(QLatin1Char('\n'));
        QCOMPARE(lines.size(), 4);
        QCOMPARE(lines.at(0), QStringLiteral("Lavender Settings 6.8.4"));
        QCOMPARE(lines.at(1), QStringLiteral("Qt ") + QLatin1String(qVersion()));
        QVERIFY(lines.at(2).startsWith(QLatin1String("KDE Frameworks 6.")));
        QVERIFY(lines.at(3).startsWith(QLatin1String("Operating system: ")));
    }

    void handlerReceivesHelpUrls()
    {
        // With the Lavender handler installed, help:/ goes to it (and nothing else is started here:
        // PATH has no khelpcenter and the docs.kde.org page goes to the browser stand-in below).
        qputenv("PATH", QByteArray());
        qputenv("BROWSER", QByteArrayLiteral("/bin/true"));
        auto *handler = new LavenderHelp::UrlHandler(this);
        QDesktopServices::setUrlHandler(QStringLiteral("help"), handler, "openHelp");
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("No handbook page for")));
        QVERIFY(QDesktopServices::openUrl(QUrl(QStringLiteral("help:/index.html"))));
        delete handler;
    }
};

QTEST_MAIN(LavenderHelpTest)

#include "lavenderhelptest.moc"
