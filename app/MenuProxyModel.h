/*
 * SPDX-FileCopyrightText: 2009 Ben Cooksley <bcooksley@kde.org>
 * SPDX-FileCopyrightText: 2007 Will Stephenson <wstephenson@kde.org>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef MENUPROXYMODEL_H
#define MENUPROXYMODEL_H

#include <KCategorizedSortFilterProxyModel>

#include <QStringList>

class MenuItem;

/**
 * @brief Provides a filter model for MenuModel
 *
 * Provides a standardised model to be used with views to filter a MenuModel.\n
 * It automatically sorts the items appropriately depending on if it is categorised
 * or not.
 * Set the filterRegExp property to the text the user typed to perform searching. Each word of it must be
 * found in one of an item's keywords (MenuModel::UserFilterRole, split at ZERO WIDTH SPACE). Matching
 * ignores case, compatibility forms (full-width letters, ligatures), accents on Latin, Greek and Cyrillic
 * letters, and punctuation, symbols and spaces inside a word, so "wifi" finds "Wi-Fi" and "ecran" finds
 * "Écran". A word made only of punctuation or symbols is matched as typed ("+" finds "C++").
 * Items that do not match the search parameters will be disabled, not hidden.
 *
 * activeRow follows the item set with setActiveItem() across filter changes, so a highlighted search
 * result never points at a row that now holds another item.
 *
 * @author Will Stephenson <wstephenson@kde.org>
 * @author Ben Cooksley <bcooksley@kde.org>
 */
class MenuProxyModel : public KCategorizedSortFilterProxyModel
{
    Q_OBJECT

    Q_PROPERTY(QString filterRegExp READ filterRegularExpression WRITE setFilterRegularExpression NOTIFY filterRegularExpressionChanged)
    /**
     * The row of the item given to setActiveItem(), or -1 when it is not shown.
     */
    Q_PROPERTY(int activeRow READ activeRow NOTIFY activeRowChanged)
    /**
     * How many pages (rows that are not categories) are shown. With a search, only pages can be opened.
     */
    Q_PROPERTY(int pageCount READ pageCount NOTIFY pageCountChanged)

public:
    /**
     * Constructs a MenuProxyModel with the specified parent.
     *
     * @param parent The QObject to use as a parent.
     */
    explicit MenuProxyModel(QObject *parent = nullptr);

    QHash<int, QByteArray> roleNames() const override;

    /**
     * Please see the Qt QSortFilterProxyModel documentation for further information.\n
     * Provides information on whether or not the QModelIndex specified by left is below right.
     *
     * @param left the QModelIndex that is being used for comparing.
     * @param right the QModelIndex to compare against.
     * @returns true if the left is below the right.
     */
    bool lessThan(const QModelIndex &left, const QModelIndex &right) const override;

    /**
     * Please see the KDE KCategorizedSortFilterProxyModel documentation for further information.\n
     * Provides information on whether or not the QModelIndex specified by left is below right.
     *
     * @param left the QModelIndex that is being used for comparing.
     * @param right the QModelIndex to compare against.
     * @returns true if the left is below the right.
     */
    bool subSortLessThan(const QModelIndex &left, const QModelIndex &right) const override;

    /**
     * Please see the Qt QSortFilterProxyModel documentation for further information.\n
     * Provides additional filtering of the MenuModel to only show categories which contain modules.
     *
     * @param source_column Please see QSortFilterProxyModel documentation.
     * @param source_parent Please see QSortFilterProxyModel documentation.
     * @returns true if the row should be displayed, false if it should not.
     */
    bool filterAcceptsRow(int source_column, const QModelIndex &source_parent) const override;

    /**
     * Please see Qt QAbstractItemModel documentation for more details.\n
     * Provides the status flags for the QModelIndex specified.
     * The item will be selectable and enabled for its status unless invalid or filtered by search terms.
     *
     * @returns The flags for the QModelIndex provided.
     */
    Qt::ItemFlags flags(const QModelIndex &index) const override;

    /**
     * Please see Qt QAbstractItemModel documentation for more details.\n
     * Reimplemented for internal reasons.
     */
    void setFilterRegularExpression(const QRegularExpression &regExp);

    /**
     * Please see Qt QAbstractItemModel documentation for more details.\n
     * Reimplemented for internal reasons.\n
     * Backs the QML filterRegExp property: the text is matched literally and case-insensitively.
     * Use the QRegularExpression overload for a real regular expression.
     */
    void setFilterRegularExpression(const QString &text);

    QString filterRegularExpression() const;

    /**
     * makes the filter show irrelevant modules (KCModuleData::isRelevant), default false
     */
    void setShowIrrelevantModules(bool show);

    /**
     * @returns whether the filter shows irrelevant modules.
     */
    bool showIrrelevantModules() const;

    /**
     * The item to follow in activeRow (the page opened from this model), or nullptr.
     */
    void setActiveItem(MenuItem *item);
    MenuItem *activeItem() const;
    int activeRow() const;
    int pageCount() const;

    /**
     * The next row from @p row (exclusive) in direction @p step (1 or -1) that keyboard focus may move to:
     * an enabled row, and with a search a page rather than a category. @p row -1 starts before the first
     * row. Returns -1 when there is none; with @p wrap the search continues at the other end.
     */
    Q_INVOKABLE int nextSelectableRow(int row, int step, bool wrap = false) const;

    /**
     * Folds text for searching: compatibility decomposition, case folding, and accents dropped from
     * Latin, Greek and Cyrillic letters. Marks that belong to other scripts are kept.
     */
    static QString searchFold(const QString &text);

    /**
     * Whether every word of @p query (as typed) is found in one of the keywords in @p keywords
     * (MenuModel::UserFilterRole text). An empty query matches everything.
     */
    static bool matchesSearch(const QString &keywords, const QString &query);

Q_SIGNALS:
    void filterRegularExpressionChanged();
    void activeRowChanged();
    void pageCountChanged();

private:
    struct Term {
        QString folded; // as typed, folded
        QString skeleton; // folded, without punctuation, symbols and spaces
    };
    static QList<Term> searchTerms(const QString &query);
    static bool matchesTerms(const QString &keywords, const QList<Term> &terms);
    bool isPage(const QModelIndex &index) const;
    void updateDerivedState();

    bool m_showIrrelevantModules : 1;
    bool m_literalFilter = true;
    QString m_filterText;
    QList<Term> m_terms;
    MenuItem *m_activeItem = nullptr;
    int m_activeRow = -1;
    int m_pageCount = 0;
};

#endif
