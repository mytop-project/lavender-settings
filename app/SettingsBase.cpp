/*
 *   SPDX-FileCopyrightText: 2009 Ben Cooksley <bcooksley@kde.org>
 *   SPDX-FileCopyrightText: 2021 Alexander Lohnau <alexander.lohnau@gmx.de>
 *   SPDX-FileCopyrightText: 2022 ivan tkachenko <me@ratijas.tk>
 *
 *   SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "SettingsBase.h"
#include <QApplication>
#include "MenuModel.h"
#include "MenuProxyModel.h"
#include "ModuleView.h"
#include "SidebarMode.h"
#include "kcmmetadatahelpers.h"
#include "lavenderhelp.h"
#include "lavenderpages.h"

#include <QDesktopServices>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFileInfo>
#include <QLabel>
#include <QTabWidget>
#include <QTextBrowser>
#include <QVBoxLayout>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QLoggingCategory>
#include <functional>
#include <cstdio>
#include <QMenu>
#include <QMenuBar>
#include <QScreen>
#include <QTimer>
#include <QUrlQuery>
#include <QtGlobal>

#include <KAboutData>
#include <KActionCollection>
#include <KConfigGroup>
#include <KDesktopFile>
#include <KFileUtils>
#include <KIO/JobUiDelegateFactory>
#include <KIO/OpenUrlJob>
#include <KLocalizedString>
#include <KStandardActions>
#include <KXMLGUIFactory>

SettingsBase::SettingsBase(SidebarMode::ApplicationMode mode, const QString &startupModule, const QStringList &startupModuleArgs, QWidget *parent)
    : KMainWindow(parent)
    , m_mode(mode)
    , m_startupModule(lavenderPageFor(startupModule))
    , m_startupModuleArgs(startupModuleArgs)
    , m_actionCollection(new KActionCollection(this))
{
    // Prepare the view area
    stackedWidget = new QStackedWidget(this);
    setCentralWidget(stackedWidget);

    m_actionCollection->addAssociatedWidget(this);

    setProperty("_breeze_no_separator", true);

    if (m_mode == SidebarMode::InfoCenter) {
        setWindowTitle(i18nd("systemsettings", "Info Center"));
        setWindowIcon(QIcon::fromTheme(QStringLiteral("hwinfo")));
    } else {
        setWindowTitle(QApplication::applicationDisplayName());
        setWindowIcon(QIcon::fromTheme(QStringLiteral("preferences-system")));
    }

    // Initialise the window so we don't flicker
    initToolBar();
    // We can now launch the delayed loading safely
    initApplication();
    // Restore window size and position
    setAutoSaveSettings();
}

SettingsBase::~SettingsBase()
{
    setSettingsDirty();
    delete rootModule;
}

QSize SettingsBase::sizeHint() const
{
    // Take the font size into account for the window size, as we do for UI elements
    const float fontSize = QFontDatabase::systemFont(QFontDatabase::GeneralFont).pointSizeF();
    const QSize targetSize = QSize(qRound(93 * fontSize), qRound(65 * fontSize));

    // on smaller or portrait-rotated screens, do not max out height and/or width
    const QSize screenSize = (QGuiApplication::primaryScreen()->availableSize() * 0.9);
    return targetSize.boundedTo(screenSize);
}

bool SettingsBase::event(QEvent *e)
{
    if (e->type() == QEvent::LanguageChange) {
        view->retranslateQml();
    }
    return KMainWindow::event(e);
}

void SettingsBase::initApplication()
{
    // Prepare the menu of all modules
    auto source = m_mode == SidebarMode::InfoCenter ? MetaDataSource::KInfoCenter : MetaDataSource::SystemSettings;
    pluginModules = withLavenderPages(findKCMsMetaData(source) << findExternalKCMModules(source));

    // The category files belong to the stock System Settings package, which installs them under
    // systemsettings/categories. Lavender Settings has its own application name, so its own
    // data directory has none; without the stock directory the sidebar is empty.
    QStringList dirs = QStandardPaths::locateAll(QStandardPaths::AppDataLocation, QStringLiteral("categories"), QStandardPaths::LocateDirectory);
    dirs += QStandardPaths::locateAll(QStandardPaths::GenericDataLocation, QStringLiteral("systemsettings/categories"), QStandardPaths::LocateDirectory);
    categories = KFileUtils::findAllUniqueFiles(dirs, QStringList(QStringLiteral("*.desktop")));
    if (categories.isEmpty()) {
        qCWarning(SYSTEMSETTINGS_APP_LOG) << "No settings categories found; the sidebar will be empty. Searched:" << dirs;
    }

    rootModule = new MenuItem(true, nullptr);
    initMenuList(rootModule);

    // Handle lost+found modules...
    if (lostFound) {
        for (const auto &metaData : std::as_const(pluginModules)) {
            auto infoItem = new MenuItem(false, lostFound);
            infoItem->setMetaData(metaData);
            qCDebug(SYSTEMSETTINGS_APP_LOG) << "Added " << metaData.pluginId();
        }
    }

    if (qEnvironmentVariableIsSet("LAVENDER_SETTINGS_DUMP_MENU")) {
        // For the CI check: print the sidebar (category path and page id) and quit.
        const std::function<void(MenuItem *, const QString &)> dump = [&dump](MenuItem *item, const QString &path) {
            for (MenuItem *child : item->children()) {
                const QString here = path + QLatin1Char('/') + child->name();
                if (child->children().isEmpty() && !child->isCategoryOwner()) {
                    std::printf("PAGE %s %s\n", here.toLocal8Bit().constData(), child->metaData().pluginId().toLocal8Bit().constData());
                } else {
                    dump(child, here);
                }
            }
        };
        dump(rootModule, QString());
        std::fflush(stdout);
        QTimer::singleShot(0, qApp, &QCoreApplication::quit);
    }

    loadCurrentView();

    // enforce minimum window size
    setMinimumSize(SettingsBase::sizeHint());

    // Change size limit after screen resolution is changed
    m_screen = qGuiApp->primaryScreen();
    connect(qGuiApp, &QGuiApplication::primaryScreenChanged, this, [this](QScreen *screen) {
        if (m_screen) {
            disconnect(m_screen, &QScreen::geometryChanged, this, &SettingsBase::slotGeometryChanged);
        }
        m_screen = screen;
        slotGeometryChanged();
        connect(m_screen, &QScreen::geometryChanged, this, &SettingsBase::slotGeometryChanged);
    });
    connect(m_screen, &QScreen::geometryChanged, this, &SettingsBase::slotGeometryChanged);
}

void SettingsBase::initToolBar()
{
    // Fill the toolbar with default actions
    // Exit is the very last action
    quitAction = m_actionCollection->addAction(KStandardActions::Quit, QStringLiteral("quit_action"), this, &QWidget::close);

    if (m_mode == SidebarMode::SystemSettings) {
        highlightChangesAction = m_actionCollection->addAction(QStringLiteral("highlight_changes"), this, [this] {
            view->toggleDefaultsIndicatorsVisibility();
        });
        highlightChangesAction->setCheckable(true);
        highlightChangesAction->setText(i18nd("systemsettings", "Highlight Changed Settings"));
        highlightChangesAction->setIcon(QIcon::fromTheme(QStringLiteral("draw-highlight")));

        showIrrelevantAction = m_actionCollection->addAction(QStringLiteral("show_irrelevant_modules"), this, [this] {
            view->toggleShowIrrelevantModules();
        });
        showIrrelevantAction->setCheckable(true);
        showIrrelevantAction->setText(
            i18ndc("systemsettings", "@option:check the pages being referred to here are System Settings KCMs", "Show Inapplicable Pages"));
        showIrrelevantAction->setIcon(QIcon::fromTheme(QStringLiteral("view-hidden")));
    }

    reportPageSpecificBugAction = m_actionCollection->addAction(QStringLiteral("report_bug_in_current_module"), this, [this] {
        QUrl bugReportUrl(view->moduleView()->activeModuleMetadata().bugReportUrl());
        if (bugReportUrl.host() == QStringLiteral("bugs.kde.org")) {
            QUrlQuery query(bugReportUrl);
            query.addQueryItem(QStringLiteral("version"), QGuiApplication::applicationVersion());
            bugReportUrl.setQuery(query);
        }
        auto job = new KIO::OpenUrlJob(bugReportUrl);
        job->setUiDelegate(KIO::createDefaultJobUiDelegate(KJobUiDelegate::AutoHandlingEnabled, nullptr));
        job->start();
    });
    reportPageSpecificBugAction->setText(i18nd("systemsettings", "Report a Bug in the Current Page…"));
    reportPageSpecificBugAction->setIcon(QIcon::fromTheme(QStringLiteral("tools-report-bug")));

    // Native Help and Report a Bug (lavenderhelp.h). The names are KDE's, so kiosk settings for
    // "help_report_bug" and "help_contents" still hide them.
    auto reportBug = m_actionCollection->addAction(KStandardActions::ReportBug, QStringLiteral("help_report_bug"), this, &SettingsBase::reportBug);
    reportBug->setToolTip(i18n("Report a problem with Lavender Settings in your web browser"));
    auto handbook = m_actionCollection->addAction(KStandardActions::HelpContents, QStringLiteral("help_contents"), this, &SettingsBase::openHandbook);
    // Lavender Settings has no handbook of its own; KDE System Settings' handbook describes it.
    handbook->setText(i18n("KDE System Settings Handbook"));
    handbook->setToolTip(i18n("Open the KDE System Settings handbook, which Lavender Settings follows"));
    auto aboutApp = m_actionCollection->addAction(QStringLiteral("help_about_app"), this, &SettingsBase::about);
    aboutApp->setText(i18n("About Lavender Settings"));
    aboutApp->setIcon(QIcon::fromTheme(QStringLiteral("help-about")));
    auto aboutSystem = m_actionCollection->addAction(QStringLiteral("help_about_system"), this, [this] {
        setStartupModule(QStringLiteral("kcm_about-distro"));
        setStartupModuleArgs({});
        reloadStartupModule();
    });
    aboutSystem->setText(i18n("About this System"));
    aboutSystem->setIcon(QIcon::fromTheme(QStringLiteral("computer")));
}

void SettingsBase::initMenuList(MenuItem *parent)
{
    // look for any categories inside this level, and recurse into them
    for (const QString &category : std::as_const(categories)) {
        const KDesktopFile file(category);
        const KConfigGroup entry = file.desktopGroup();
        QString parentCategory;
        QString parentCategory2;
        if (m_mode == SidebarMode::InfoCenter) {
            parentCategory = entry.readEntry("X-KDE-KInfoCenter-Parent-Category");
        } else {
            parentCategory = entry.readEntry("X-KDE-System-Settings-Parent-Category");
            parentCategory2 = entry.readEntry("X-KDE-System-Settings-Parent-Category-V2");
        }

        if (parentCategory == parent->category() ||
            // V2 entries must not be empty if they want to become a proper category.
            (!parentCategory2.isEmpty() && parentCategory2 == parent->category())) {
            auto menuItem = new MenuItem(true, parent);
            menuItem->setCategoryConfig(file);
            if (entry.readEntry("X-KDE-System-Settings-Category") == QLatin1String("lost-and-found")) {
                lostFound = menuItem;
                continue;
            }
            initMenuList(menuItem);
        }
    }

    // scan for any modules at this level and add them
    for (const auto &metaData : std::as_const(pluginModules)) {
        QString category;
        QString categoryv2;
        if (m_mode == SidebarMode::InfoCenter) {
            category = metaData.value(QStringLiteral("X-KDE-KInfoCenter-Category"));
        } else {
            category = metaData.value(QStringLiteral("X-KDE-System-Settings-Parent-Category"));
            categoryv2 = metaData.value(QStringLiteral("X-KDE-System-Settings-Parent-Category-V2"));
        }
        const QString parentCategoryKcm = parent->systemsettingsCategoryModule();
        bool isCategoryOwner = false;

        if (!parentCategoryKcm.isEmpty() && parentCategoryKcm == metaData.pluginId()) {
            parent->setMetaData(metaData);
            isCategoryOwner = true;
        }

        if (!parent->category().isEmpty() && (category == parent->category() || categoryv2 == parent->category())) {
            if (!metaData.isHidden()) {
                // Add the module info to the menu
                auto infoItem = new MenuItem(false, parent);
                infoItem->setMetaData(metaData);
                infoItem->setCategoryOwner(isCategoryOwner);

                if (m_mode == SidebarMode::InfoCenter && metaData.pluginId() == QStringLiteral("kcm_about-distro")) {
                    homeModule = infoItem;
                } else if (m_mode == SidebarMode::SystemSettings && metaData.pluginId() == QStringLiteral("kcm_landingpage")) {
                    homeModule = infoItem;
                }
            }
        }
    }

    parent->sortChildrenByWeight();
}

bool SettingsBase::queryClose()
{
    bool changes = true;
    changes = view->moduleView()->resolveChanges();
    return changes;
}

void SettingsBase::setStartupModule(const QString &startupModule)
{
    m_startupModule = lavenderPageFor(startupModule);
    view->setStartupModule(m_startupModule);
}

void SettingsBase::setStartupModuleArgs(const QStringList &startupModuleArgs)
{
    m_startupModuleArgs = startupModuleArgs;

    view->setStartupModuleArgs(startupModuleArgs);
}

void SettingsBase::reloadStartupModule()
{
    view->reloadStartupModule();
}

void SettingsBase::about()
{
    delete aboutDialog;
    const KAboutData data = KAboutData::applicationData();
    aboutDialog = new QDialog(this);
    aboutDialog->setWindowTitle(i18n("About Lavender Settings"));
    auto layout = new QVBoxLayout(aboutDialog);
    auto title = new QLabel(data.displayName() + QStringLiteral(" ") + data.version(), aboutDialog);
    QFont titleFont = title->font();
    titleFont.setBold(true);
    title->setFont(titleFont);
    title->setTextFormat(Qt::PlainText);
    layout->addWidget(title);
    auto description = new QLabel(data.shortDescription(), aboutDialog);
    description->setWordWrap(true);
    description->setTextFormat(Qt::PlainText);
    layout->addWidget(description);
    auto tabs = new QTabWidget(aboutDialog);
    auto credits = new QTextBrowser(tabs);
    QStringList creditsText{data.copyrightStatement(),
        i18n("Lavender Settings is based on KDE System Settings. Upstream authors and contributors retain their credit.")};
    for (const auto &author : data.authors()) {
        creditsText.append(author.name() + QStringLiteral(" — ") + author.task() + QStringLiteral("\n") + author.emailAddress());
    }
    for (const auto &credit : data.credits()) {
        creditsText.append(credit.name() + QStringLiteral(" — ") + credit.task());
    }
    credits->setPlainText(creditsText.join(QStringLiteral("\n\n")));
    tabs->addTab(credits, i18n("Credits"));
    auto license = new QTextBrowser(tabs);
    QStringList licenseText;
    for (const auto &entry : data.licenses()) {
        licenseText.append(entry.text());
    }
    license->setPlainText(licenseText.join(QStringLiteral("\n\n")));
    tabs->addTab(license, i18n("License"));
    layout->addWidget(tabs);
    auto buttons = new QDialogButtonBox(QDialogButtonBox::Close, aboutDialog);
    connect(buttons, &QDialogButtonBox::rejected, aboutDialog, &QDialog::close);
    layout->addWidget(buttons);
    aboutDialog->resize(sizeHint().boundedTo(QSize(640, 470)));
    aboutDialog->show();
}

void SettingsBase::openHandbook()
{
    QDesktopServices::openUrl(LavenderHelp::handbookUrl());
}

void SettingsBase::reportBug()
{
    const KAboutData data = KAboutData::applicationData();
    const QUrl url = LavenderHelp::bugReportUrl(data.bugAddress(), data.displayName(), LavenderHelp::versionDetails());
    if (!url.isValid()) {
        qCWarning(SYSTEMSETTINGS_APP_LOG) << "No bug report address for" << data.displayName();
        return;
    }
    QDesktopServices::openUrl(url);
}

void SettingsBase::loadCurrentView()
{
    view = new SidebarMode(this, m_mode, m_startupModule, m_startupModuleArgs, m_actionCollection, homeModule, rootModule);
    connect(view, &SidebarMode::viewChanged, this, &SettingsBase::viewChange);

    if (stackedWidget->indexOf(view->mainWidget()) == -1) {
        stackedWidget->addWidget(view->mainWidget());
    }

    if (highlightChangesAction) {
        highlightChangesAction->setChecked(view->defaultsIndicatorsVisible());
    }

    viewChange(false);

    stackedWidget->setCurrentWidget(view->mainWidget());

    view->giveFocus();

    // Update visibility of the "report a bug on this page" and "report bug in general"
    // actions based on whether the current page has a bug report URL set
    auto reportGeneralBugAction = m_actionCollection->action(QStringLiteral("help_report_bug"));
    if (reportGeneralBugAction) {
        reportGeneralBugAction->setVisible(false);
    }
    auto moduleView = view->moduleView();
    connect(moduleView, &ModuleView::moduleChanged, this, [this, moduleView, reportGeneralBugAction] {
        reportPageSpecificBugAction->setVisible(!moduleView->activeModuleMetadata().bugReportUrl().isEmpty());
        if (reportGeneralBugAction) {
            reportGeneralBugAction->setVisible(!reportPageSpecificBugAction->isVisible());
        }
    });

    show();

    if (const QString text = qEnvironmentVariable("LAVENDER_SETTINGS_SEARCH"); !text.isEmpty()) {
        // For the CI check of the installed application: search the sidebar with the installed pages'
        // own metadata, print the pages found (id and name in the session's language), open the first
        // one as Enter in the search field does, and quit.
        QTimer::singleShot(0, this, [this, text] {
            auto model = qobject_cast<MenuProxyModel *>(view->searchModel());
            model->setFilterRegularExpression(text);
            std::printf("RESULTS %d\n", model->pageCount());
            for (int i = 0; i < model->rowCount(); ++i) {
                const QModelIndex index = model->index(i, 0);
                if (index.data(MenuModel::IsCategoryRole).toBool()) {
                    continue;
                }
                auto item = index.data(MenuModel::MenuItemRole).value<MenuItem *>();
                std::printf("RESULT %s|%s\n", item->metaData().pluginId().toLocal8Bit().constData(), item->name().toLocal8Bit().constData());
            }
            std::fflush(stdout);
            const int row = model->nextSelectableRow(-1, 1, false);
            if (row >= 0) {
                view->loadModule(model->index(row, 0));
            }
            QTimer::singleShot(1000, this, [this, row] {
                // Without a result the start page stays open; only a page opened from the results counts.
                const QString opened = view->moduleView()->activeModuleMetadata().pluginId();
                if (row >= 0 && !opened.isEmpty()) {
                    std::printf("OPENED %s|%d\n", opened.toLocal8Bit().constData(), view->activeSearchRow());
                }
                std::fflush(stdout);
                QCoreApplication::quit();
            });
        });
    }

    if (const QString name = qEnvironmentVariable("LAVENDER_SETTINGS_TRIGGER_ACTION"); !name.isEmpty()) {
        // For the CI check of the installed application: print the menu's actions (name, text,
        // shortcut, visible), trigger the named one as a click would, and quit.
        QTimer::singleShot(0, this, [this, name] {
            for (const char *id : {"report_bug_in_current_module", "help_report_bug", "help_contents", "help_about_app", "help_about_system"}) {
                if (QAction *action = m_actionCollection->action(QLatin1String(id))) {
                    std::printf("ACTION %s|%s|%s|%d\n",
                                id,
                                action->text().toLocal8Bit().constData(),
                                action->shortcut().toString(QKeySequence::PortableText).toLocal8Bit().constData(),
                                int(action->isVisible()));
                }
            }
            std::fflush(stdout);
            if (QAction *action = m_actionCollection->action(name)) {
                action->trigger();
            } else {
                std::printf("NO ACTION %s\n", name.toLocal8Bit().constData());
                std::fflush(stdout);
            }
            QTimer::singleShot(3000, qApp, &QCoreApplication::quit);
        });
    }
}

void SettingsBase::viewChange(bool state)
{
    setCaption(view->moduleView()->activeModuleName(), state);
}

void SettingsBase::slotGeometryChanged()
{
    setMinimumSize(SettingsBase::sizeHint());
    setSettingsDirty();
}

#include "moc_SettingsBase.cpp"
