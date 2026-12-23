# The Devices page (tracker #1012 section 9): the shared QML module com.oniimediaworks.rainbow.devices (client of
# com.oniimediaworks.rainbow.Devices1 plus shared views) and the KCM kcm_rainbow_devices.
find_package(Qt6 ${QT_MIN_VERSION} REQUIRED COMPONENTS Core DBus Qml Quick)
find_package(KF6 ${KF6_MIN_VERSION} REQUIRED COMPONENTS KCMUtils I18n CoreAddons)
include(ECMQmlModule)

ecm_add_qml_module(rainbowdevices URI com.oniimediaworks.rainbow.devices GENERATE_PLUGIN_SOURCE)
target_sources(rainbowdevices PRIVATE lib/devicesclient.cpp lib/devicesclient.h)
# The generated QML type registrations include the header by its bare name.
target_include_directories(rainbowdevices PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/lib)
set_source_files_properties(lib/qml/Kinds.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
ecm_target_qml_sources(rainbowdevices SOURCES lib/qml/Kinds.qml lib/qml/Fingerprint.qml lib/qml/DeviceRow.qml lib/qml/TileSheet.qml)
target_link_libraries(rainbowdevices PRIVATE Qt6::DBus Qt6::Qml Qt6::Quick KF6::I18n)
ecm_finalize_qml_module(rainbowdevices DESTINATION ${KDE_INSTALL_QMLDIR})

kcmutils_add_qml_kcm(kcm_rainbow_devices SOURCES devices_kcm.cpp INSTALL_NAMESPACE "plasma/kcms/systemsettings")
target_link_libraries(kcm_rainbow_devices PRIVATE KF6::KCMUtilsQuick KF6::CoreAddons KF6::I18n)

install(FILES dbus/com.oniimediaworks.rainbow.Devices1.xml DESTINATION ${KDE_INSTALL_DATADIR}/onii-rainbow/devices)

if(BUILD_TESTING)
    find_package(Qt6 ${QT_MIN_VERSION} REQUIRED COMPONENTS Test)
    add_executable(devicesclienttest tests/devicesclienttest.cpp lib/devicesclient.cpp)
    target_include_directories(devicesclienttest PRIVATE lib)
    target_link_libraries(devicesclienttest PRIVATE Qt6::DBus Qt6::Qml Qt6::Test)
    add_test(NAME devicesclienttest COMMAND devicesclienttest)
endif()
