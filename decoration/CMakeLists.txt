add_definitions(-DTRANSLATION_DOMAIN="qdrnt_kwin_deco")

################# includes #################
include_directories(${CMAKE_SOURCE_DIR}/common)
include_directories(${CMAKE_BINARY_DIR}/common)

################# newt target #################
### plugin classes
set(qdrntdecoration_SRCS
    qdrntbutton.cpp
    qdrntdecoration.cpp
    qdrntsettingsprovider.cpp
    qdrntexceptionlist.cpp
)

### build library
kconfig_add_kcfg_files(qdrntdecoration_SRCS qdrntsettings.kcfgc)
add_library(qdrntdecoration MODULE
    ${qdrntdecoration_SRCS}
    ${qdrntdecoration_config_PART_FORMS_HEADERS})

set_target_properties(qdrntdecoration PROPERTIES
    OUTPUT_NAME org.kde.qdrnt
)

target_link_libraries(qdrntdecoration
    PRIVATE
        qdrntcommon6
        Qt6::DBus
        KF6::CoreAddons
        KF6::ConfigGui
        KF6::GuiAddons
        KF6::I18n
        KF6::IconThemes
        KDecoration3::KDecoration
        KF6::ColorScheme
)

install(TARGETS qdrntdecoration DESTINATION ${KDE_INSTALL_PLUGINDIR}/${KDECORATION_PLUGIN_DIR})
install(FILES qdrntsettingsdata.kcfg DESTINATION ${KDE_INSTALL_KCFGDIR} RENAME qdrnt-decoration.kcfg)

add_subdirectory(config)

