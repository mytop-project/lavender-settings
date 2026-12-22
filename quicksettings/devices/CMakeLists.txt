# The Devices quick setting, twice: stock Plasma Mobile (stage 1) loads it from share/plasma/quicksettings; the Lilac
# session (stage 2) finds the copy under its own prefix first, which imports Lilac's renamed quick settings module.
set(DEVICES_TILE_ID com.oniimediaworks.lilac.quicksetting.devices)
set(LILAC_PREFIX "/usr/lib/lilac" CACHE PATH "Where the Lilac session's own files live")

set(QUICKSETTINGS_MODULE org.kde.plasma.private.mobileshell.quicksettingsplugin)
configure_file(main.qml.in ${CMAKE_CURRENT_BINARY_DIR}/stock/contents/ui/main.qml @ONLY)
set(QUICKSETTINGS_MODULE com.oniimediaworks.rainbow.mobileshell.quicksettingsplugin)
configure_file(main.qml.in ${CMAKE_CURRENT_BINARY_DIR}/lilac/contents/ui/main.qml @ONLY)

foreach(variant stock lilac)
    file(COPY metadata.json DESTINATION ${CMAKE_CURRENT_BINARY_DIR}/${variant})
endforeach()
install(DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/stock/ DESTINATION ${KDE_INSTALL_DATADIR}/plasma/quicksettings/${DEVICES_TILE_ID})
install(DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/lilac/ DESTINATION ${LILAC_PREFIX}/share/plasma/quicksettings/${DEVICES_TILE_ID})
