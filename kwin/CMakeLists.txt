# The KWin effects. A project of its own: KWin only loads effects built for exactly
# its version, so they are rebuilt with every KWin update, the theme is not.
cmake_minimum_required(VERSION 3.20)
project(qdrnt-kwin-effects CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(QT_MAJOR_VERSION 6)
set(QT_DEFAULT_MAJOR_VERSION 6)

find_package(ECM 6.30 REQUIRED NO_MODULE)
list(APPEND CMAKE_MODULE_PATH ${ECM_MODULE_PATH})
include(KDEInstallDirs)
include(KDECMakeSettings)
include(KDECompilerSettings NO_POLICY_SCOPE)
kde_enable_exceptions()

# KWinConfig.cmake forgets Widgets
find_package(Qt6 6.11 REQUIRED COMPONENTS Core Gui Widgets DBus Quick ShaderTools)
find_package(KF6 6.30 REQUIRED COMPONENTS Config CoreAddons KIO Service WindowSystem)
find_package(KDecoration3 REQUIRED)
find_package(KWin REQUIRED)

# the plugin's id is its file name; build/plugins is a ready QT_PLUGIN_PATH
function(qdrnt_add_effect name)
    kcoreaddons_add_plugin(${name} INSTALL_NAMESPACE "kwin/effects/plugins")
    target_sources(${name} PRIVATE ${ARGN})
    target_include_directories(${name} PRIVATE ${CMAKE_SOURCE_DIR}/common)
    target_link_libraries(${name} PRIVATE KWin::kwin KDecoration3::KDecoration Qt6::DBus Qt6::Quick KF6::ConfigCore KF6::CoreAddons)
    set_target_properties(${name} PROPERTIES LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/plugins/kwin/effects/plugins")
endfunction()

foreach(effect veil motion gestures)
    if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${effect}/CMakeLists.txt)
        add_subdirectory(${effect})
    endif()
endforeach()
