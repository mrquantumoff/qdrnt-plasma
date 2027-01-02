cmake_minimum_required(VERSION 3.16)
project(qdrnt-plasma VERSION 1.5.1)

# The style, decoration and common/ start as a renamed fork of Breeze 6.8.4
# (tools/import-breeze.py). Qt 6 only.

set(KF6_MIN_VERSION "6.30.0")
set(QT_MIN_VERSION "6.11.0")
set(KDE_COMPILERSETTINGS_LEVEL "5.82")
set(QT_MAJOR_VERSION 6)

find_package(ECM ${KF6_MIN_VERSION} REQUIRED NO_MODULE)
set(CMAKE_MODULE_PATH ${ECM_MODULE_PATH})

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(QT_NO_CREATE_VERSIONLESS_TARGETS ON)

option(BUILD_TESTING "Build the testing tree." OFF)
option(BUILD_WITH_QTQUICK "Build with Qt Quick features enabled" ON)
option(WITH_DECORATIONS "Build the qdrnt window decoration for KWin" ON)

include(GenerateExportHeader)
include(FeatureSummary)
include(ECMQtDeclareLoggingCategory)
include(ECMInstallIcons)
include(KDEInstallDirs6)
include(KDECMakeSettings)
include(KDECompilerSettings NO_POLICY_SCOPE)

find_package(Qt6 ${QT_MIN_VERSION} REQUIRED CONFIG COMPONENTS Widgets Core Svg DBus)
set(HAVE_QTDBUS ${Qt6DBus_FOUND})
if(BUILD_WITH_QTQUICK)
    find_package(Qt6 ${QT_MIN_VERSION} REQUIRED COMPONENTS Quick ShaderTools)
endif()

find_package(KF6 ${KF6_MIN_VERSION} REQUIRED COMPONENTS
    CoreAddons ColorScheme Config GuiAddons I18n IconThemes WindowSystem KCMUtils)
find_package(KF6FrameworkIntegration ${KF6_MIN_VERSION} CONFIG REQUIRED)

set(QDRNT_HAVE_KSTYLE ${KF6FrameworkIntegration_FOUND})
set(QDRNT_HAVE_QTQUICK ${Qt6Quick_FOUND})

add_subdirectory(common)
add_subdirectory(style)
if(WITH_DECORATIONS)
    find_package(KDecoration3 REQUIRED)
    add_subdirectory(decoration)
endif()
if(BUILD_WITH_QTQUICK)
    add_subdirectory(kwin-settings)
    option(WITH_WIDGETS "Build the widgets for Plasma" ON)
    if(WITH_WIDGETS)
        add_subdirectory(widgets)
    endif()
endif()

# ---- everything that is not compiled: adapter, Plasma style, global theme

find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(QDRNT_LIBDIR ${KDE_INSTALL_LIBDIR}/qdrnt-plasma)

# the adapter and the modules it loads
install(PROGRAMS adapt/qdrnt-adapt DESTINATION ${KDE_INSTALL_BINDIR})
install(FILES adapt/qdrnt_palette.py desktoptheme/build-desktoptheme.py DESTINATION ${QDRNT_LIBDIR})
file(GLOB QDRNT_APPS CONFIGURE_DEPENDS adapt/qdrnt_apps/*.py)
install(FILES ${QDRNT_APPS} DESTINATION ${QDRNT_LIBDIR}/qdrnt_apps)
configure_file(adapt/systemd/qdrnt-adapt.service.in ${CMAKE_CURRENT_BINARY_DIR}/qdrnt-adapt.service @ONLY)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/qdrnt-adapt.service DESTINATION ${KDE_INSTALL_SYSTEMDUSERUNITDIR})

# The GTK theme. It is Breeze's with rules on top, so that has to be next to it (breeze-gtk).
set(QDRNT_GTK ${CMAKE_CURRENT_BINARY_DIR}/gtk/qdrnt-glass)
file(GLOB QDRNT_GTK_ASSETS CONFIGURE_DEPENDS gtk/assets/*.svg)
add_custom_command(
    OUTPUT ${QDRNT_GTK}/gtk-4.0/gtk.css
    COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/gtk/build-gtk-theme.py ${QDRNT_GTK}
    DEPENDS gtk/build-gtk-theme.py ${QDRNT_GTK_ASSETS}
    COMMENT "Generating the qdrnt Glass GTK theme")
add_custom_target(qdrnt-gtk ALL DEPENDS ${QDRNT_GTK}/gtk-4.0/gtk.css)
install(DIRECTORY ${QDRNT_GTK} DESTINATION ${KDE_INSTALL_DATADIR}/themes)

# the Plasma style, generated at the default glass opacity
set(QDRNT_DESKTOPTHEME ${CMAKE_CURRENT_BINARY_DIR}/desktoptheme/qdrnt-glass)
add_custom_command(
    OUTPUT ${QDRNT_DESKTOPTHEME}/metadata.json
    COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/desktoptheme/build-desktoptheme.py ${QDRNT_DESKTOPTHEME}
    DEPENDS desktoptheme/build-desktoptheme.py
    COMMENT "Generating the qdrnt Glass Plasma style")
# a colour scheme for before qdrnt-adapt has run: the Quadrant blue fallback
add_custom_command(
    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/QdrntGlass.colors
    COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/adapt/qdrnt-adapt --fallback --scheme-only > ${CMAKE_CURRENT_BINARY_DIR}/QdrntGlass.colors
    DEPENDS adapt/qdrnt-adapt adapt/qdrnt_palette.py ${QDRNT_APPS}
    COMMENT "Generating the fallback qdrnt Glass colour scheme")
add_custom_command(
    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/QdrntGlass.colorscheme
    COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/adapt/qdrnt-adapt --fallback --konsole-only > ${CMAKE_CURRENT_BINARY_DIR}/QdrntGlass.colorscheme
    DEPENDS adapt/qdrnt-adapt adapt/qdrnt_palette.py ${QDRNT_APPS}
    COMMENT "Generating the fallback qdrnt Glass Konsole colour scheme")
add_custom_target(qdrnt-data ALL DEPENDS ${QDRNT_DESKTOPTHEME}/metadata.json ${CMAKE_CURRENT_BINARY_DIR}/QdrntGlass.colors
    ${CMAKE_CURRENT_BINARY_DIR}/QdrntGlass.colorscheme)

install(DIRECTORY ${QDRNT_DESKTOPTHEME} DESTINATION ${KDE_INSTALL_DATADIR}/plasma/desktoptheme)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/QdrntGlass.colors DESTINATION ${KDE_INSTALL_DATADIR}/color-schemes)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/QdrntGlass.colorscheme DESTINATION ${KDE_INSTALL_DATADIR}/konsole)
install(DIRECTORY lookandfeel/org.qdrnt.glass.desktop DESTINATION ${KDE_INSTALL_DATADIR}/plasma/look-and-feel)
install(DIRECTORY tabbox/qdrnt-glass DESTINATION ${KDE_INSTALL_DATADIR}/kwin/tabbox)
# a KWin effect that is a script: unlike the ones in kwin/ it runs in every version of KWin
install(DIRECTORY matte/ DESTINATION ${KDE_INSTALL_DATADIR}/kwin/effects/qdrnt_matte)
install(DIRECTORY peek/ DESTINATION ${KDE_INSTALL_DATADIR}/kwin/effects/qdrnt_peek)
install(DIRECTORY logout/ DESTINATION ${KDE_INSTALL_DATADIR}/kwin/effects/qdrnt_logout)

# qdrnt Glass Light: the dark global theme with another name, colour scheme and previews. Plasma
# tells light from dark by the scheme's window colour, for its switch at sunrise and sunset.
add_custom_command(
    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/QdrntGlassLight.colors
    COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/adapt/qdrnt-adapt --fallback --light --scheme-only > ${CMAKE_CURRENT_BINARY_DIR}/QdrntGlassLight.colors
    DEPENDS adapt/qdrnt-adapt adapt/qdrnt_palette.py ${QDRNT_APPS}
    COMMENT "Generating the fallback qdrnt Glass Light colour scheme")
add_custom_target(qdrnt-data-light ALL DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/QdrntGlassLight.colors)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/QdrntGlassLight.colors DESTINATION ${KDE_INSTALL_DATADIR}/color-schemes)

set(QDRNT_DARK lookandfeel/org.qdrnt.glass.desktop)
set(QDRNT_LIGHT ${CMAKE_CURRENT_BINARY_DIR}/lookandfeel/org.qdrnt.glass.light.desktop)
foreach(file metadata.json contents/defaults)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${QDRNT_DARK}/${file})
    file(READ ${QDRNT_DARK}/${file} text)
    string(REPLACE "\"Id\": \"org.qdrnt.glass.desktop\"" "\"Id\": \"org.qdrnt.glass.light.desktop\"" text "${text}")
    string(REPLACE "[KSplash]\nTheme=org.qdrnt.glass.desktop" "[KSplash]\nTheme=org.qdrnt.glass.light.desktop" text "${text}")
    string(REPLACE "\"qdrnt Glass\"" "\"qdrnt Glass Light\"" text "${text}")
    string(REPLACE "ColorScheme=QdrntGlass" "ColorScheme=QdrntGlassLight" text "${text}")
    file(GENERATE OUTPUT ${QDRNT_LIGHT}/${file} CONTENT "${text}")
endforeach()
install(DIRECTORY ${QDRNT_LIGHT} ${CMAKE_CURRENT_SOURCE_DIR}/lookandfeel/org.qdrnt.glass.light.desktop
    DESTINATION ${KDE_INSTALL_DATADIR}/plasma/look-and-feel)
install(DIRECTORY ${QDRNT_DARK}/contents DESTINATION ${KDE_INSTALL_DATADIR}/plasma/look-and-feel/org.qdrnt.glass.light.desktop
    PATTERN defaults EXCLUDE PATTERN previews EXCLUDE)

# The icon theme for users qdrnt-adapt has not run for, such as the login screen's, which would
# have no icons at all without it. KDE needs a theme to have a folder: this one is empty, and
# isn't in qdrnt-adapt's copies, so it doesn't affect them.
install(FILES icons/Papirus-qdrnt/index.theme DESTINATION ${KDE_INSTALL_ICONDIR}/Papirus-qdrnt)
install(DIRECTORY DESTINATION ${KDE_INSTALL_ICONDIR}/Papirus-qdrnt/fallback)

feature_summary(WHAT ALL INCLUDE_QUIET_PACKAGES FATAL_ON_MISSING_REQUIRED_PACKAGES)
