# The Devices page and quick setting alone (LAVENDER_SETTINGS_DEVICES_ONLY), for Alpine edge, where the rest of
# Lavender Settings is not built (tracker #1012 stage 1). Included from the top-level CMakeLists right after project().
find_package(ECM ${KF6_MIN_VERSION} REQUIRED NO_MODULE)
set(CMAKE_MODULE_PATH ${ECM_MODULE_PATH})
include(KDEInstallDirs)
include(KDECMakeSettings)
include(KDECompilerSettings NO_POLICY_SCOPE)
include(ECMQmlModule)
add_definitions(-DQT_NO_URL_CAST_FROM_STRING)
add_subdirectory(kcms/devices)
add_subdirectory(quicksettings/devices)
