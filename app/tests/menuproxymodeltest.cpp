// SPDX-FileCopyrightText: 2026 Onii Mediaworks
// SPDX-License-Identifier: GPL-2.0-or-later
//
// MenuProxyModel search: the filterRegExp text typed in CategoriesPage.qml is matched literally and
// case-insensitively; the QRegularExpression overload still takes a real pattern.

#include "MenuItem.h"
#include "MenuModel.h"
#include "MenuProxyModel.h"

#include <QRegularExpression>
#include <QSignalSpy>
#include <QStandardItemModel>
#include <QTest>

#include <memory>
#include <vector>

class MenuProxyModelTest : public QObject
{
    Q_OBJECT

private:
    // Rows are matched on MenuModel::UserFilterRole, as the real menu model does. Each row also carries a
    // plain (non-category, relevant) MenuItem because the unfiltered path of the proxy reads one.
    std::vector<std::unique_ptr<MenuItem>> m_items;

    void fill(QStandardItemModel &source)
    {
        const QStringList keywords = {
            QStringLiteral("Wi-Fi [wireless]"),
            QStringLiteral("C++ toolchain"),
            QStringLiteral("Display"),
            QStringLiteral("Sound (audio)"),
            QStringLiteral("a.b"),
            QStringLiteral("axb"),
        };
        for (const QString &text : keywords) {
            auto *item = new QStandardItem(text);
            item->setData(text, MenuModel::UserFilterRole);
            m_items.push_back(std::make_unique<MenuItem>(false, nullptr));
            item->setData(QVariant::fromValue(m_items.back().get()), MenuModel::MenuItemRole);
            item->setData(true, MenuModel::IsRelevantRole);
            source.appendRow(item);
        }
    }

    static QStringList visible(const MenuProxyModel &proxy)
    {
        QStringList rows;
        for (int i = 0; i < proxy.rowCount(); ++i) {
            rows << proxy.index(i, 0).data(Qt::DisplayRole).toString();
        }
        rows.sort();
        return rows;
    }

private Q_SLOTS:
    void literalMetacharacters_data()
    {
        QTest::addColumn<QString>("text");
        QTest::addColumn<QStringList>("expected");
        QTest::newRow("open bracket") << QStringLiteral("[") << QStringList{QStringLiteral("Wi-Fi [wireless]")};
        QTest::newRow("plus") << QStringLiteral("+") << QStringList{QStringLiteral("C++ toolchain")};
        QTest::newRow("open paren") << QStringLiteral("(") << QStringList{QStringLiteral("Sound (audio)")};
        QTest::newRow("dot is not a wildcard") << QStringLiteral("a.b") << QStringList{QStringLiteral("a.b")};
        QTest::newRow("star matches nothing") << QStringLiteral("*") << QStringList{};
        QTest::newRow("backslash matches nothing") << QStringLiteral("\\") << QStringList{};
    }

    void literalMetacharacters()
    {
        QFETCH(QString, text);
        QFETCH(QStringList, expected);
        QStandardItemModel source;
        fill(source);
        MenuProxyModel proxy;
        proxy.setSourceModel(&source);

        proxy.setFilterRegularExpression(text);

        QCOMPARE(proxy.filterRegularExpression(), text); // QML property reads back what was typed
        QCOMPARE(visible(proxy), expected);
    }

    void normalSearch()
    {
        QStandardItemModel source;
        fill(source);
        MenuProxyModel proxy;
        proxy.setSourceModel(&source);

        proxy.setFilterRegularExpression(QStringLiteral("disp"));
        QCOMPARE(visible(proxy), QStringList{QStringLiteral("Display")});
        proxy.setFilterRegularExpression(QStringLiteral("zzz"));
        QCOMPARE(proxy.rowCount(), 0);
    }

    void caseInsensitive()
    {
        QStandardItemModel source;
        fill(source);
        MenuProxyModel proxy;
        proxy.setSourceModel(&source);

        proxy.setFilterRegularExpression(QStringLiteral("DISPLAY"));
        QCOMPARE(visible(proxy), QStringList{QStringLiteral("Display")});
        proxy.setFilterRegularExpression(QStringLiteral("c++"));
        QCOMPARE(visible(proxy), QStringList{QStringLiteral("C++ toolchain")});
    }

    void clearingShowsEverything()
    {
        QStandardItemModel source;
        fill(source);
        MenuProxyModel proxy;
        proxy.setSourceModel(&source);

        proxy.setFilterRegularExpression(QStringLiteral("["));
        QCOMPARE(proxy.rowCount(), 1);
        proxy.setFilterRegularExpression(QString());
        QCOMPARE(proxy.filterRegularExpression(), QString());
        QCOMPARE(proxy.rowCount(), source.rowCount());
    }

    void changeSignalOnlyOnChange()
    {
        QStandardItemModel source;
        fill(source);
        MenuProxyModel proxy;
        proxy.setSourceModel(&source);
        QSignalSpy spy(&proxy, &MenuProxyModel::filterRegularExpressionChanged);

        proxy.setFilterRegularExpression(QStringLiteral("+"));
        proxy.setFilterRegularExpression(QStringLiteral("+"));
        QCOMPARE(spy.count(), 1);
        proxy.setFilterRegularExpression(QString());
        QCOMPARE(spy.count(), 2);
    }

    void regularExpressionOverloadStillWorks()
    {
        QStandardItemModel source;
        fill(source);
        MenuProxyModel proxy;
        proxy.setSourceModel(&source);

        proxy.setFilterRegularExpression(QRegularExpression(QStringLiteral("^a.b$"), QRegularExpression::CaseInsensitiveOption));
        QCOMPARE(visible(proxy), (QStringList{QStringLiteral("a.b"), QStringLiteral("axb")}));
    }
};

QTEST_GUILESS_MAIN(MenuProxyModelTest)
#include "menuproxymodeltest.moc"
