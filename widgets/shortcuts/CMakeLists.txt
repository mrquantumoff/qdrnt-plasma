# The global shortcuts, in a widget and in a window of their own. Plasma 6.8 has the model only
# inside the settings page, so model/ is a copy from plasma-desktop 6.8.4 (kcms/keys).

find_package(KF6 ${KF6_MIN_VERSION} REQUIRED COMPONENTS Config Crash DBusAddons GlobalAccel ItemModels Service)

set(accel_xml ${KGLOBALACCEL_DBUS_INTERFACES_DIR}/kf6_org.kde.KGlobalAccel.xml)
set_source_files_properties(${accel_xml} PROPERTIES INCLUDE "kglobalaccel.h" NO_NAMESPACE TRUE CLASSNAME "KGlobalAccelInterface")
qt_add_dbus_interface(accel_SRCS ${accel_xml} kglobalaccel_interface)
set(component_xml ${KGLOBALACCEL_DBUS_INTERFACES_DIR}/kf6_org.kde.kglobalaccel.Component.xml)
set_source_files_properties(${component_xml} PROPERTIES INCLUDE "kglobalaccel.h" NO_NAMESPACE TRUE CLASSNAME "KGlobalAccelComponentInterface")
qt_add_dbus_interface(accel_SRCS ${component_xml} kglobalaccel_component_interface)

ecm_qt_declare_logging_category(accel_SRCS HEADER kcmkeys_debug.h IDENTIFIER KCMKEYS CATEGORY_NAME org.qdrnt.shortcuts)

add_library(qdrnt-shortcutsmodel STATIC
    model/basemodel.cpp model/filteredmodel.cpp model/globalaccelmodel.cpp ${accel_SRCS})
set_target_properties(qdrnt-shortcutsmodel PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(qdrnt-shortcutsmodel PUBLIC model ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries(qdrnt-shortcutsmodel
    PUBLIC Qt6::Core Qt6::Gui
    PRIVATE Qt6::DBus KF6::ConfigGui KF6::GlobalAccel KF6::I18n KF6::Service)

plasma_add_applet(org.qdrnt.shortcuts
    QML_SOURCES main.qml SectionHeader.qml
    CPP_SOURCES shortcutsmodel.h shortcutsmodel.cpp
    GENERATE_APPLET_CLASS
)
target_link_libraries(org.qdrnt.shortcuts PRIVATE Qt6::DBus Qt6::Qml KF6::CoreAddons KF6::ItemModels KF6::Service qdrnt-shortcutsmodel)

add_executable(qdrnt-shortcuts window/main.cpp)
target_compile_definitions(qdrnt-shortcuts PRIVATE QDRNT_VERSION="${PROJECT_VERSION}")
qt_policy(SET QTP0001 NEW) # in qrc:/qt/qml, where the engine looks
ecm_add_qml_module(qdrnt-shortcuts URI org.qdrnt.shortcuts)
ecm_target_qml_sources(qdrnt-shortcuts SOURCES window/Shortcuts.qml)
target_link_libraries(qdrnt-shortcuts PRIVATE
    Qt6::Widgets Qt6::Quick KF6::CoreAddons KF6::Crash KF6::DBusAddons KF6::I18n KF6::WindowSystem qdrnt-shortcutsmodel)
install(TARGETS qdrnt-shortcuts DESTINATION ${KDE_INSTALL_BINDIR})
# the first place gives it the shortcut, the second puts it in the menu
install(PROGRAMS window/org.qdrnt.shortcuts.desktop DESTINATION ${KDE_INSTALL_DATADIR}/kglobalaccel)
install(PROGRAMS window/org.qdrnt.shortcuts.desktop DESTINATION ${KDE_INSTALL_APPDIR})
