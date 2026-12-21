cmake_minimum_required(VERSION 3.16)
project(qdrnt-plasma VERSION 0.1.0)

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
set(QT_NO_CREATE_VERSIONLESS_FUNCTIONS ON)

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
    find_package(Qt6 ${QT_MIN_VERSION} REQUIRED COMPONENTS Quick)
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

feature_summary(WHAT ALL INCLUDE_QUIET_PACKAGES FATAL_ON_MISSING_REQUIRED_PACKAGES)
