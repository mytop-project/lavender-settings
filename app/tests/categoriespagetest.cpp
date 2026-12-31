// SPDX-FileCopyrightText: 2026 Onii Mediaworks
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The sidebar's search, driven through the real CategoriesPage.qml with the keyboard: translated and
// English labels from module metadata, punctuation, accents and several words, no results, keyboard
// focus that skips category headings, Enter opening the selected page, and a highlighted result that
// follows its page (never a stale row) while the search changes.
//
// The models are the real ones (MenuItem, MenuModel, KDescendantsProxyModel, MenuProxyModel) over
// synthetic KPluginMetaData. Only the "systemsettings" object (SidebarMode in the application) is a
// stand-in: it records which page loadModule() was asked to open.

#include "MenuItem.h"
#include "MenuModel.h"
#include "MenuProxyModel.h"

#include <QAbstractItemModel>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickWindow>
#include <QTemporaryDir>
#include <QTest>

#include <KDescendantsProxyModel>
#include <KDesktopFile>
#include <KLocalizedQmlContext>
#include <KLocalizedString>
#include <KPluginMetaData>

class FakeSidebar : public QObject
{
    Q_OBJECT
    Q_PROPERTY(qreal devicePixelRatio READ devicePixelRatio CONSTANT)
    Q_PROPERTY(QAbstractItemModel *searchModel READ searchModel CONSTANT)
    Q_PROPERTY(QAbstractItemModel *categoryModel READ categoryModel CONSTANT)
    Q_PROPERTY(int activeSearchRow READ activeSearchRow NOTIFY activeSearchRowChanged)
    Q_PROPERTY(int activeCategoryRow READ activeCategoryRow CONSTANT)
    Q_PROPERTY(bool actionMenuVisible READ no CONSTANT)
    Q_PROPERTY(bool defaultsIndicatorsVisible READ no CONSTANT)

public:
    MenuProxyModel *search = nullptr;
    MenuProxyModel *categories = nullptr;
    MenuItem *opened = nullptr;
    int loads = 0;

    qreal devicePixelRatio() const
    {
        return 1.0;
    }
    QAbstractItemModel *searchModel() const
    {
        return search;
    }
    QAbstractItemModel *categoryModel() const
    {
        return categories;
    }
    int activeSearchRow() const
    {
        return search->activeRow(); // as SidebarMode::activeSearchRow()
    }
    int activeCategoryRow() const
    {
        return -1;
    }
    bool no() const
    {
        return false;
    }

    Q_INVOKABLE void loadModule(const QModelIndex &index, const QStringList & = {})
    {
        opened = index.data(MenuModel::MenuItemRole).value<MenuItem *>();
        ++loads;
        // As SidebarMode::loadModule() for a search result.
        search->setActiveItem(index.model() == search ? opened : nullptr);
    }
    Q_INVOKABLE void giveFocus()
    {
    }
    Q_INVOKABLE void focusNext()
    {
    }
    Q_INVOKABLE void showActionMenu(const QPoint &)
    {
    }
    Q_INVOKABLE QString actionIconName(QObject *) const
    {
        return {};
    }

Q_SIGNALS:
    void activeSearchRowChanged();
};

class CategoriesPageTest : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;
    MenuItem *m_root = nullptr;
    MenuModel *m_model = nullptr;
    KDescendantsProxyModel *m_flat = nullptr;
    FakeSidebar m_sidebar;
    QQmlApplicationEngine *m_engine = nullptr;
    QQuickWindow *m_window = nullptr;
    QQuickItem *m_field = nullptr;
    QQuickItem *m_list = nullptr;

    MenuItem *category(const QString &id, const QString &name, int weight)
    {
        const QString path = m_dir.filePath(id + QLatin1String(".desktop"));
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly)) {
            qFatal("cannot write %s", qPrintable(path));
        }
        file.write(QStringLiteral("[Desktop Entry]\nType=Service\nName=%1\nIcon=preferences-system\nX-KDE-System-Settings-Category=%2\nX-KDE-Weight=%3\n")
                       .arg(name, id)
                       .arg(weight)
                       .toUtf8());
        file.close();
        auto item = new MenuItem(true, m_root);
        item->setCategoryConfig(KDesktopFile(path));
        return item;
    }

    static void page(MenuItem *parent, const QByteArray &json)
    {
        QJsonParseError error;
        const QJsonObject object = QJsonDocument::fromJson(json, &error).object();
        if (error.error != QJsonParseError::NoError) {
            qFatal("bad test metadata: %s", qPrintable(error.errorString()));
        }
        const QString id = object.value(QLatin1String("KPlugin")).toObject().value(QLatin1String("Id")).toString();
        auto item = new MenuItem(false, parent);
        item->setMetaData(KPluginMetaData(object, id));
    }

    void type(const QString &text)
    {
        m_field->forceActiveFocus();
        QTRY_VERIFY(m_field->hasActiveFocus());
        m_field->setProperty("text", QString());
        for (const QChar c : text) { // QTest::keyClicks() takes only a QWidget
            QTest::keyClick(m_window, c.toLatin1());
        }
        QCOMPARE(m_field->property("text").toString(), text);
    }

    void key(Qt::Key k)
    {
        QTest::keyClick(m_window, k);
    }

    QString currentText() const
    {
        auto current = m_list->property("currentItem").value<QQuickItem *>();
        return current ? current->property("text").toString() : QString();
    }

    int currentIndex() const
    {
        return m_list->property("currentIndex").toInt();
    }

    QStringList rows() const
    {
        QStringList names;
        for (int i = 0; i < m_sidebar.search->rowCount(); ++i) {
            names << m_sidebar.search->index(i, 0).data().toString();
        }
        return names;
    }

    int rowOf(const QString &name) const
    {
        return rows().indexOf(name);
    }

private Q_SLOTS:
    void initTestCase()
    {
        // German UI: translated names and keywords come from the metadata's [de] entries.
        QLocale::setDefault(QLocale(QLocale::German, QLocale::Germany));
        KLocalizedString::setApplicationDomain(QByteArrayLiteral("systemsettings"));
        QVERIFY(m_dir.isValid());

        m_root = new MenuItem(true, nullptr);
        MenuItem *network = category(QStringLiteral("network"), QStringLiteral("Network"), 10);
        page(network, R"({"KPlugin": {"Id": "kcm_test_wifi", "Name": "Wi-Fi", "Name[de]": "WLAN", "Description": "Wireless networks"},
                         "X-KDE-Keywords": "wireless,network", "X-KDE-Keywords[de]": "Drahtlos,Netzwerk", "X-KDE-Weight": 10})");
        page(network, R"({"KPlugin": {"Id": "kcm_test_bluetooth", "Name": "Bluetooth"},
                         "X-KDE-Keywords": "pairing,devices", "X-KDE-Keywords[de]": "Kopplung,Geräte", "X-KDE-Weight": 20})");
        MenuItem *appearance = category(QStringLiteral("appearance"), QStringLiteral("Appearance"), 20);
        page(appearance, R"({"KPlugin": {"Id": "kcm_test_colors", "Name": "Colors", "Name[de]": "Farben"},
                            "X-KDE-Keywords": "theme,scheme", "X-KDE-Keywords[de]": "Farbschema,Design", "X-KDE-Weight": 10})");
        page(appearance, R"({"KPlugin": {"Id": "kcm_test_display", "Name": "Display & Monitor", "Name[de]": "Anzeige & Monitor"},
                            "X-KDE-Keywords": "Écran,screen", "X-KDE-Weight": 20})");

        // As SidebarMode::initEvent().
        m_model = new MenuModel(m_root, this);
        m_sidebar.categories = new MenuProxyModel(this);
        m_sidebar.categories->setCategorizedModel(true);
        m_sidebar.categories->setSourceModel(m_model);
        m_sidebar.categories->sort(0);
        m_flat = new KDescendantsProxyModel(this);
        m_flat->setSourceModel(m_model);
        m_sidebar.search = new MenuProxyModel(this);
        m_sidebar.search->setCategorizedModel(true);
        m_sidebar.search->setSourceModel(m_flat);
        connect(m_sidebar.search, &MenuProxyModel::activeRowChanged, &m_sidebar, &FakeSidebar::activeSearchRowChanged);

        qmlRegisterAnonymousType<QAbstractItemModel>("", 1);
        m_engine = new QQmlApplicationEngine(this);
        m_engine->addImportPath(QStringLiteral(CATEGORIES_PAGE_TEST_IMPORT_DIR));
        m_engine->rootContext()->setContextObject(new KLocalizedQmlContext(m_engine));
        m_engine->rootContext()->setContextProperty(QStringLiteral("systemsettings"), &m_sidebar);
        m_engine->load(QUrl::fromLocalFile(QStringLiteral(CATEGORIES_PAGE_TEST_WINDOW)));
        QCOMPARE(m_engine->rootObjects().size(), 1);
        m_window = qobject_cast<QQuickWindow *>(m_engine->rootObjects().first());
        QVERIFY(m_window);
        m_window->show();
        m_window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(m_window));
        m_field = m_window->findChild<QQuickItem *>(QStringLiteral("searchField"));
        m_list = m_window->findChild<QQuickItem *>(QStringLiteral("categoryView"));
        QVERIFY(m_field);
        QVERIFY(m_list);
    }

    void init()
    {
        m_sidebar.opened = nullptr;
        m_sidebar.loads = 0;
        m_sidebar.search->setActiveItem(nullptr);
    }

    void translatedLabelOpensWithKeyboard()
    {
        type(QStringLiteral("wlan"));
        QCOMPARE(rows(), (QStringList{QStringLiteral("Network"), QStringLiteral("WLAN")}));
        // What a screen reader hears on the search field (Accessible.description).
        QCOMPARE(m_field->property("resultSummary").toString(), i18ndcp("systemsettings", "@info:status search results", "%1 setting found", "%1 settings found", 1));

        key(Qt::Key_Down); // past the "Network" heading, straight to the page
        QTRY_VERIFY(m_list->property("activeFocus").toBool());
        QCOMPARE(currentText(), QStringLiteral("WLAN"));
        key(Qt::Key_Return);
        QVERIFY(m_sidebar.opened);
        QCOMPARE(m_sidebar.opened->name(), QStringLiteral("WLAN"));
        QCOMPARE(m_sidebar.activeSearchRow(), 1);
        QCOMPARE(currentIndex(), 1);
    }

    void matching_data()
    {
        QTest::addColumn<QString>("text");
        QTest::addColumn<QStringList>("pages");

        const QString wlan = QStringLiteral("WLAN");
        const QString display = QStringLiteral("Anzeige & Monitor");
        QTest::newRow("translated keyword") << QStringLiteral("drahtlos") << QStringList{wlan};
        QTest::newRow("English name in German") << QStringLiteral("wi-fi") << QStringList{wlan};
        QTest::newRow("English keyword in German") << QStringLiteral("wireless") << QStringList{wlan};
        QTest::newRow("punctuation left out") << QStringLiteral("wifi") << QStringList{wlan};
        QTest::newRow("punctuation as a space") << QStringLiteral("WI FI") << QStringList{wlan};
        QTest::newRow("full-width letters") << QStringLiteral("ｗｌａｎ") << QStringList{wlan};
        QTest::newRow("accent left out") << QStringLiteral("ecran") << QStringList{display};
        QTest::newRow("umlaut left out") << QStringLiteral("gerate") << QStringList{QStringLiteral("Bluetooth")};
        QTest::newRow("several words") << QStringLiteral("monitor anzeige") << QStringList{display};
        QTest::newRow("words across keywords") << QStringLiteral("farb design") << QStringList{QStringLiteral("Farben")};
        QTest::newRow("symbol as typed") << QStringLiteral("&") << QStringList{display};
        QTest::newRow("trailing punctuation") << QStringLiteral("farben!") << QStringList{QStringLiteral("Farben")};
        QTest::newRow("no join across keywords") << QStringLiteral("wlandrahtlos") << QStringList{};
        QTest::newRow("one word missing") << QStringLiteral("farben wlan") << QStringList{};
    }

    void matching()
    {
        QFETCH(QString, text);
        QFETCH(QStringList, pages);
        m_field->setProperty("text", text);
        QStringList found;
        for (int i = 0; i < m_sidebar.search->rowCount(); ++i) {
            const QModelIndex index = m_sidebar.search->index(i, 0);
            if (!index.data(MenuModel::IsCategoryRole).toBool()) {
                found << index.data().toString();
            }
        }
        QCOMPARE(found, pages);
        QCOMPARE(m_sidebar.search->pageCount(), pages.size());
        QCOMPARE(m_list->property("count").toInt(), m_sidebar.search->rowCount());
    }

    void noResults()
    {
        type(QStringLiteral("zzqx"));
        QCOMPARE(m_list->property("count").toInt(), 0);
        QCOMPARE(m_sidebar.search->pageCount(), 0);
        QCOMPARE(m_field->property("resultSummary").toString(), i18ndc("systemsettings", "A search yielded no results", "No items matching your search"));
        key(Qt::Key_Down); // nothing to go to: focus stays in the search field
        QVERIFY(m_field->hasActiveFocus());
        key(Qt::Key_Return);
        QCOMPARE(m_sidebar.loads, 0);
    }

    void keyboardSkipsHeadingsAndWraps()
    {
        type(QStringLiteral("e"));
        // Network, WLAN, Bluetooth, Appearance, Farben, Anzeige & Monitor
        QCOMPARE(rowOf(QStringLiteral("Appearance")), 3);
        key(Qt::Key_Down);
        QTRY_COMPARE(currentText(), QStringLiteral("WLAN"));
        key(Qt::Key_Down);
        QCOMPARE(currentText(), QStringLiteral("Bluetooth"));
        key(Qt::Key_Down); // over the "Appearance" heading
        QCOMPARE(currentText(), QStringLiteral("Farben"));
        key(Qt::Key_Down);
        QCOMPARE(currentText(), QStringLiteral("Anzeige & Monitor"));
        QCOMPARE(m_sidebar.search->nextSelectableRow(5, 1, true), 1);
        QCOMPARE(m_sidebar.search->nextSelectableRow(5, 1, false), -1);
        key(Qt::Key_Down); // wraps to the first page, not the first heading
        QCOMPARE(currentText(), QStringLiteral("WLAN"));
        key(Qt::Key_Up); // above the first page is the search field
        QTRY_VERIFY(m_field->hasActiveFocus());
        QCOMPARE(currentIndex(), -1);
    }

    void enterInSearchFieldOpensFirstPage()
    {
        type(QStringLiteral("farb"));
        key(Qt::Key_Return);
        QVERIFY(m_sidebar.opened);
        QCOMPARE(m_sidebar.opened->name(), QStringLiteral("Farben"));
        QCOMPARE(currentText(), QStringLiteral("Farben"));
        QVERIFY(m_field->hasActiveFocus()); // typing can go on
    }

    void highlightFollowsItsPage()
    {
        // Open Bluetooth (row 2), then narrow the search: the highlight moves with it.
        type(QStringLiteral("e"));
        key(Qt::Key_Down);
        key(Qt::Key_Down);
        QTRY_COMPARE(currentText(), QStringLiteral("Bluetooth"));
        key(Qt::Key_Return);
        QCOMPARE(m_sidebar.activeSearchRow(), 2);
        m_field->setProperty("text", QStringLiteral("u"));
        QCOMPARE(rows(), (QStringList{QStringLiteral("Network"), QStringLiteral("Bluetooth")}));
        QCOMPARE(m_sidebar.activeSearchRow(), 1);
        QTRY_COMPARE(currentText(), QStringLiteral("Bluetooth"));

        // Open WLAN (row 1), then search for something else: row 1 is now Farben, which must not be
        // shown as the open page.
        type(QStringLiteral("e"));
        key(Qt::Key_Down);
        QTRY_COMPARE(currentText(), QStringLiteral("WLAN"));
        key(Qt::Key_Return);
        QCOMPARE(m_sidebar.activeSearchRow(), 1);
        m_field->setProperty("text", QStringLiteral("farb"));
        QCOMPARE(rowOf(QStringLiteral("Farben")), 1);
        QCOMPARE(m_sidebar.activeSearchRow(), -1);
        QTRY_COMPARE(currentIndex(), -1);
    }

    void cleanupTestCase()
    {
        delete m_engine;
        m_engine = nullptr;
    }
};

QTEST_MAIN(CategoriesPageTest)

#include "categoriespagetest.moc"
