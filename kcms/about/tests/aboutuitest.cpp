// SPDX-FileCopyrightText: 2026 Onii Mediaworks
// SPDX-License-Identifier: GPL-2.0-or-later

#include <KPluginMetaData>
#include <KQuickConfigModule>
#include <KQuickConfigModuleLoader>

#include <QClipboard>
#include <QGuiApplication>
#include <QQuickItem>
#include <QQuickWindow>
#include <QtTest>
#include <memory>

class AboutUiTest : public QObject
{
    Q_OBJECT

    static QQuickItem *findItem(QQuickItem *item, const QString &name)
    {
        if (item->objectName() == name) {
            return item;
        }
        for (QQuickItem *child : item->childItems()) {
            if (auto match = findItem(child, name)) {
                return match;
            }
        }
        return nullptr;
    }

private Q_SLOTS:
    void nativePageAndCopy()
    {
        const KPluginMetaData metadata(QStringLiteral(ABOUT_PLUGIN_PATH));
        QVERIFY(metadata.isValid());
        auto result = KQuickConfigModuleLoader::loadModule(metadata);
        QVERIFY2(result.plugin, qPrintable(result.errorString));
        const std::unique_ptr<KQuickConfigModule> module(result.plugin);
        QQuickItem *page = module->mainUi();
        QVERIFY2(page, qPrintable(module->errorString()));

        QQuickWindow window;
        window.resize(960, 800);
        page->setParentItem(window.contentItem());
        page->setSize(QSizeF(window.size()));
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));

        auto button = findItem(page, QStringLiteral("lavenderAboutCopyDetails"));
        QVERIFY(button);
        QTRY_VERIFY(button->isVisible() && button->width() > 0 && button->height() > 0);
        const QPoint position = button->mapToScene(QPointF(button->width() / 2, button->height() / 2)).toPoint();
        QVERIFY(QRect(QPoint(), window.size()).contains(position));
        QGuiApplication::clipboard()->setText(QStringLiteral("before"));
        QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, position);
        QTRY_VERIFY(QGuiApplication::clipboard()->text().contains(QStringLiteral("Operating system:")));
        const QString text = QGuiApplication::clipboard()->text();
        QVERIFY(text.contains(QStringLiteral("Lavender Settings version:")));
        QVERIFY(text.contains(QStringLiteral("Usable memory:")));
        QVERIFY(!text.contains(QStringLiteral("Serial")));
        if (const QString screenshot = qEnvironmentVariable("LAVENDER_ABOUT_TEST_SCREENSHOT"); !screenshot.isEmpty()) {
            QVERIFY(window.grabWindow().save(screenshot));
        }

        page->setParentItem(nullptr); // module owns its page
    }
};

QTEST_MAIN(AboutUiTest)
#include "aboutuitest.moc"
