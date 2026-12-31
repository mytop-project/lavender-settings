
add_executable(systemsettings)
ecm_add_qml_module(systemsettings URI org.kde.systemsettings GENERATE_PLUGIN_SOURCE)

ki18n_wrap_ui(systemsettings externalModule.ui)

target_sources(systemsettings PRIVATE
    main.cpp
    SettingsBase.cpp
    SettingsBase.h
    SidebarMode.cpp
    SidebarMode.h
    ExternalAppModule.cpp
    ExternalAppModule.h
    kcmmetadatahelpers.h
    lavenderhelp.cpp
    lavenderhelp.h
    lavenderpages.h
    MenuItem.cpp
    MenuItem.h
    MenuModel.cpp
    MenuModel.h
    MenuProxyModel.cpp
    MenuProxyModel.h
    ModuleView.cpp
    ModuleView.h
)

ecm_target_qml_sources(systemsettings SOURCES
    qml/CategoriesPage.qml
    qml/CategoryItem.qml
    qml/HamburgerMenuButton.qml
    qml/IntroPage.qml
    qml/Main.qml
    qml/SideBarItem.qml
    qml/SubCategoryPage.qml
    RESOURCES
    images/plasma-logo.svg
)

target_compile_definitions(systemsettings PRIVATE -DPROJECT_VERSION="${PROJECT_VERSION}")
# Lavender's own pages are installed here, not in Qt's plugin path, so only Lavender Settings lists them.
set(LAVENDER_SETTINGS_PLUGIN_DIR "${KDE_INSTALL_FULL_LIBDIR}/lavender-settings/plugins")
target_compile_definitions(systemsettings PRIVATE LAVENDER_SETTINGS_PLUGIN_DIR="${LAVENDER_SETTINGS_PLUGIN_DIR}")
install(DIRECTORY DESTINATION "${LAVENDER_SETTINGS_PLUGIN_DIR}/plasma/kcms/systemsettings")

target_link_libraries(systemsettings PRIVATE
    systemsettings_debug
    KF6::Crash
    KF6::ItemViews
    KF6::ItemModels
    KF6::KCMUtils
    KF6::I18n
    KF6::IconThemes
    KF6::KIOWidgets
    KF6::Service
    KF6::WindowSystem
    KF6::XmlGui
    KF6::DBusAddons
    KF6::ConfigGui
    KF6::GuiAddons # UrlHanlder handles help:/ urls
    KF6::AuthCore
    KF6::I18nQml
    KF6::ColorScheme
    Plasma::Activities
    Qt::QuickWidgets
    Qt::Qml
    Qt::Quick
)

kconfig_target_kcfg_file(systemsettings FILE systemsettings-config.kcfg CLASS_NAME Settings MUTATORS)

set_target_properties(systemsettings PROPERTIES OUTPUT_NAME lavender-settings)
install(TARGETS systemsettings ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})
install(PROGRAMS lavender-settings-launch DESTINATION ${KDE_INSTALL_BINDIR})
install(FILES com.oniimediaworks.lavendersettings.desktop DESTINATION ${KDE_INSTALL_APPDIR})

ecm_finalize_qml_module(systemsettings)

if(BUILD_TESTING)
    find_package(Qt6 ${QT_MIN_VERSION} REQUIRED COMPONENTS Test)
    add_executable(menuproxymodeltest tests/menuproxymodeltest.cpp MenuProxyModel.cpp MenuItem.cpp)
    target_include_directories(menuproxymodeltest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(menuproxymodeltest PRIVATE Qt6::Core Qt6::Gui Qt6::Test KF6::ItemModels KF6::ItemViews KF6::KCMUtils KF6::Service KF6::ConfigCore KF6::CoreAddons)
    add_test(NAME menuproxymodeltest COMMAND menuproxymodeltest)
    set_tests_properties(menuproxymodeltest PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    add_executable(lavenderhelptest tests/lavenderhelptest.cpp lavenderhelp.cpp)
    target_include_directories(lavenderhelptest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(lavenderhelptest PRIVATE systemsettings_debug Qt6::Core Qt6::Gui Qt6::Test KF6::CoreAddons KF6::I18n)
    add_test(NAME lavenderhelptest COMMAND lavenderhelptest)
    set_tests_properties(lavenderhelptest PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()
