/*
 * SPDX-FileCopyrightText: 2009 Ben Cooksley <bcooksley@kde.org>
 * SPDX-FileCopyrightText: 2007 Will Stephenson <wstephenson@kde.org>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "MenuProxyModel.h"

#include "MenuItem.h"
#include "MenuModel.h"

#include <KPluginMetaData>

#include <algorithm>

MenuProxyModel::MenuProxyModel(QObject *parent)
    : KCategorizedSortFilterProxyModel(parent)
    , m_showIrrelevantModules(false)
{
    setSortRole(MenuModel::UserSortRole);
    setFilterRole(MenuModel::UserFilterRole);
    setFilterCaseSensitivity(Qt::CaseInsensitive);

    // Rows move whenever the filter or the source changes; keep activeRow and pageCount on the same items.
    connect(this, &QAbstractItemModel::rowsInserted, this, &MenuProxyModel::updateDerivedState);
    connect(this, &QAbstractItemModel::rowsRemoved, this, &MenuProxyModel::updateDerivedState);
    connect(this, &QAbstractItemModel::modelReset, this, &MenuProxyModel::updateDerivedState);
    connect(this, &QAbstractItemModel::layoutChanged, this, &MenuProxyModel::updateDerivedState);
}

QString MenuProxyModel::searchFold(const QString &text)
{
    const QString decomposed = text.normalized(QString::NormalizationForm_KD);
    QString folded;
    folded.reserve(decomposed.size());
    QChar::Script baseScript = QChar::Script_Unknown;
    for (const QChar c : decomposed) {
        if (c.category() == QChar::Mark_NonSpacing) {
            // An accent on a Latin, Greek or Cyrillic letter: "É" is searched as "e". In scripts such as
            // Devanagari or Thai the marks are vowels, so they stay.
            if (baseScript == QChar::Script_Latin || baseScript == QChar::Script_Greek || baseScript == QChar::Script_Cyrillic) {
                continue;
            }
        } else {
            baseScript = c.script();
        }
        folded.append(c);
    }
    return folded.toCaseFolded();
}

namespace
{
QString skeletonOf(const QString &folded)
{
    QString skeleton;
    skeleton.reserve(folded.size());
    for (const QChar c : folded) {
        if (!c.isPunct() && !c.isSymbol() && !c.isSpace() && c.category() != QChar::Other_Format) {
            skeleton.append(c);
        }
    }
    return skeleton;
}
}

QList<MenuProxyModel::Term> MenuProxyModel::searchTerms(const QString &query)
{
    QList<Term> terms;
    const QString folded = searchFold(query);
    QString word;
    const auto flush = [&terms, &word] {
        if (!word.isEmpty()) {
            terms.append({word, skeletonOf(word)});
            word.clear();
        }
    };
    for (const QChar c : folded) {
        if (c.isSpace()) {
            flush();
        } else {
            word.append(c);
        }
    }
    flush();
    return terms;
}

bool MenuProxyModel::matchesTerms(const QString &keywords, const QList<Term> &terms)
{
    if (terms.isEmpty()) {
        return true;
    }
    // MenuModel joins the keywords with ZERO WIDTH SPACE; a word must be found inside one keyword, so
    // "ssl" does not match the keywords "keys" and "slow" (https://bugs.kde.org/show_bug.cgi?id=487855).
    QList<Term> folded;
    const QStringList list = keywords.split(QChar(u'\u200B'), Qt::SkipEmptyParts);
    folded.reserve(list.size());
    for (const QString &keyword : list) {
        const QString f = searchFold(keyword);
        folded.append({f, skeletonOf(f)});
    }
    for (const Term &term : terms) {
        const bool found = std::any_of(folded.cbegin(), folded.cend(), [&term](const Term &keyword) {
            return (!term.skeleton.isEmpty() && keyword.skeleton.contains(term.skeleton)) || keyword.folded.contains(term.folded);
        });
        if (!found) {
            return false;
        }
    }
    return true;
}

bool MenuProxyModel::matchesSearch(const QString &keywords, const QString &query)
{
    return matchesTerms(keywords, searchTerms(query));
}

QHash<int, QByteArray> MenuProxyModel::roleNames() const
{
    QHash<int, QByteArray> names = KCategorizedSortFilterProxyModel::roleNames();
    names[KCategorizedSortFilterProxyModel::CategoryDisplayRole] = "categoryDisplayRole";
    return names;
}

bool MenuProxyModel::lessThan(const QModelIndex &left, const QModelIndex &right) const
{
    if (isCategorizedModel()) {
        return KCategorizedSortFilterProxyModel::lessThan(left, right);
    }

    QVariant leftWeight = left.data(MenuModel::UserSortRole);
    QVariant rightWeight = right.data(MenuModel::UserSortRole);

    if (leftWeight.toInt() == rightWeight.toInt()) {
        return left.data().toString() < right.data().toString();
    }

    return leftWeight.toInt() < rightWeight.toInt();
}

bool MenuProxyModel::subSortLessThan(const QModelIndex &left, const QModelIndex &right) const
{
    if (isCategorizedModel()) {
        QVariant leftWeight = left.data(MenuModel::UserSortRole);
        QVariant rightWeight = right.data(MenuModel::UserSortRole);

        if (!leftWeight.isValid() || !rightWeight.isValid()) {
            return KCategorizedSortFilterProxyModel::subSortLessThan(left, right);
        } else {
            if (leftWeight.toInt() == rightWeight.toInt()) {
                return left.data().toString() < right.data().toString();
            } else {
                return leftWeight.toInt() < rightWeight.toInt();
            }
        }
    }
    return KCategorizedSortFilterProxyModel::subSortLessThan(left, right);
}

bool MenuProxyModel::filterAcceptsRow(int source_row, const QModelIndex &source_parent) const
{
    const QModelIndex index = sourceModel()->index(source_row, 0, source_parent);
    auto mItem = index.data(Qt::UserRole).value<MenuItem *>();

    // Search can find irrelevant modules.
    if (!m_filterText.isEmpty()) {
        if (m_literalFilter) {
            return matchesTerms(index.data(filterRole()).toString(), m_terms);
        }
        return KCategorizedSortFilterProxyModel::filterAcceptsRow(source_row, source_parent);
    }

    // Don't show empty categories
    if (mItem->menu() && mItem->children().isEmpty()) {
        return false;
    }

    if (!m_showIrrelevantModules && !index.data(MenuModel::IsRelevantRole).toBool()) {
        return false;
    }

    // accept only systemsettings categories that have (relevant) children
    if (mItem->isSystemsettingsCategory()) {
        if (mItem->children().isEmpty()) {
            return false;
        }

        if (!m_showIrrelevantModules) {
            bool hasRelevantChildren = false;
            for (int i = 0; i < sourceModel()->rowCount(index); ++i) {
                const QModelIndex childIndex = sourceModel()->index(i, 0, index);
                if (childIndex.data(MenuModel::IsRelevantRole).toBool()) {
                    hasRelevantChildren = true;
                    break;
                }
            }

            return hasRelevantChildren;
        }
    }

    return true;
}

void MenuProxyModel::setShowIrrelevantModules(bool show)
{
    if (m_showIrrelevantModules == show) {
        return;
    }
    beginFilterChange(); // Qt 6.9 API
    m_showIrrelevantModules = show;
    invalidateRowsFilter();
    updateDerivedState();
}

bool MenuProxyModel::showIrrelevantModules() const
{
    return m_showIrrelevantModules;
}

Qt::ItemFlags MenuProxyModel::flags(const QModelIndex &index) const
{
    if (!index.isValid()) {
        return Qt::NoItemFlags;
    }

    const QString matchText = index.data(MenuModel::UserFilterRole).toString();
    const bool matched =
        m_literalFilter ? matchesTerms(matchText, m_terms) : matchText.contains(KCategorizedSortFilterProxyModel::filterRegularExpression());

    if (!matched) {
        return Qt::NoItemFlags;
    } else {
        return Qt::ItemIsEnabled | Qt::ItemIsSelectable;
    }
}

void MenuProxyModel::setFilterRegularExpression(const QString &text)
{
    // The QML-facing filterRegExp property carries what the user typed, so match it literally.
    if (text == m_filterText) {
        return;
    }
    m_filterText = text;
    m_literalFilter = true;
    m_terms = searchTerms(text); // before the base class filters again with it
    Q_EMIT layoutAboutToBeChanged();
    KCategorizedSortFilterProxyModel::setFilterRegularExpression(
        QRegularExpression(QRegularExpression::escape(text), QRegularExpression::CaseInsensitiveOption));
    Q_EMIT layoutChanged();
    Q_EMIT filterRegularExpressionChanged();
    updateDerivedState();
}

QString MenuProxyModel::filterRegularExpression() const
{
    return m_filterText;
}

void MenuProxyModel::setFilterRegularExpression(const QRegularExpression &regExp)
{
    m_filterText = regExp.pattern();
    m_literalFilter = false;
    m_terms.clear();
    Q_EMIT layoutAboutToBeChanged();
    KCategorizedSortFilterProxyModel::setFilterRegularExpression(regExp);
    Q_EMIT layoutChanged();
    updateDerivedState();
}

bool MenuProxyModel::isPage(const QModelIndex &index) const
{
    return !index.data(MenuModel::IsCategoryRole).toBool();
}

void MenuProxyModel::setActiveItem(MenuItem *item)
{
    m_activeItem = item;
    updateDerivedState();
}

MenuItem *MenuProxyModel::activeItem() const
{
    return m_activeItem;
}

int MenuProxyModel::activeRow() const
{
    return m_activeRow;
}

int MenuProxyModel::pageCount() const
{
    return m_pageCount;
}

void MenuProxyModel::updateDerivedState()
{
    int row = -1;
    int pages = 0;
    const int count = sourceModel() ? rowCount() : 0;
    for (int i = 0; i < count; ++i) {
        const QModelIndex idx = index(i, 0);
        if (m_activeItem && idx.data(MenuModel::MenuItemRole).value<MenuItem *>() == m_activeItem) {
            row = i;
        }
        if (isPage(idx)) {
            ++pages;
        }
    }
    if (row != m_activeRow) {
        m_activeRow = row;
        Q_EMIT activeRowChanged();
    }
    if (pages != m_pageCount) {
        m_pageCount = pages;
        Q_EMIT pageCountChanged();
    }
}

int MenuProxyModel::nextSelectableRow(int row, int step, bool wrap) const
{
    const int count = sourceModel() ? rowCount() : 0;
    if (count == 0 || (step != 1 && step != -1)) {
        return -1;
    }
    int r = std::clamp(row, -1, count);
    for (int i = 0; i < count; ++i) {
        r += step;
        if (r < 0 || r >= count) {
            if (!wrap) {
                return -1;
            }
            r = r < 0 ? count - 1 : 0;
        }
        const QModelIndex idx = index(r, 0);
        // With a search the categories are shown only as headings for their pages.
        if ((flags(idx) & Qt::ItemIsEnabled) && (m_filterText.isEmpty() || isPage(idx))) {
            return r;
        }
    }
    return -1;
}

#include "moc_MenuProxyModel.cpp"
