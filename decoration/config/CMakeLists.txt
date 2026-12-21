set(qdrntdecoration_config_SRCS
    ../qdrntexceptionlist.cpp
    qdrntconfigwidget.cpp
    qdrntdetectwidget.cpp
    qdrntexceptiondialog.cpp
    qdrntexceptionlistwidget.cpp
    qdrntexceptionmodel.cpp
    qdrntitemmodel.cpp
)
ki18n_wrap_ui(qdrntdecoration_config_SRCS
   ui/qdrntconfigurationui.ui
   ui/qdrntexceptiondialog.ui
   ui/qdrntexceptionlistwidget.ui
)

kcoreaddons_add_plugin(kcm_qdrntdecoration SOURCES kcm_qdrntdecoration.cpp ${qdrntdecoration_config_SRCS} INSTALL_NAMESPACE "${KDECORATION_KCM_PLUGIN_DIR}")
kconfig_add_kcfg_files(kcm_qdrntdecoration ../qdrntsettings.kcfgc)
target_include_directories(kcm_qdrntdecoration PRIVATE ${CMAKE_SOURCE_DIR}/decoration ${CMAKE_BINARY_DIR}/decoration/)
target_link_libraries(kcm_qdrntdecoration
    PUBLIC
        Qt6::Core
        Qt6::Gui
        Qt6::DBus
    PRIVATE
        KF6::ConfigCore
        KF6::CoreAddons
        KF6::GuiAddons
        KF6::I18n
        KF6::IconThemes
        KF6::KCMUtils
)
kcmutils_generate_desktop_file(kcm_qdrntdecoration)

# kcmshell6 < 6.27.0 doesn't know the --smoke-test param, so skip this test for
# now.
# TODO: Drop this when KF6_MIN_VERSION >= 6.27.0
if(KF6KCMUtils_VERSION VERSION_GREATER_EQUAL "6.27.0")
    add_test(NAME kcm_qdrntdecoration_smoketest COMMAND kcmshell6 -style Qdrnt --smoke-test ${KDECORATION_KCM_PLUGIN_DIR}/kcm_qdrntdecoration)
    set_tests_properties(kcm_qdrntdecoration_smoketest PROPERTIES
        ENVIRONMENT_MODIFICATION QT_PLUGIN_PATH=path_list_prepend:${CMAKE_BINARY_DIR}/bin
    )
endif()
