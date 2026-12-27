# The settings page of the KWin effects in ../kwin. It only talks to KWin over D-Bus,
# so unlike them it does not depend on KWin's version.
add_definitions(-DTRANSLATION_DOMAIN=\"kcm_qdrnteffects\")

kcmutils_add_qml_kcm(kcm_qdrnteffects SOURCES kcm.cpp)
kconfig_add_kcfg_files(kcm_qdrnteffects effectssettings.kcfgc GENERATE_MOC)
target_link_libraries(kcm_qdrnteffects PRIVATE
    Qt6::DBus
    KF6::ConfigGui
    KF6::CoreAddons
    KF6::I18n
    KF6::KCMUtils
    KF6::KCMUtilsQuick
)
