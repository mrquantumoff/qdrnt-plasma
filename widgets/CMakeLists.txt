# Widgets for Plasma. Each has an id of its own (org.qdrnt.*), so the ones of Plasma stay as they are.

find_package(Plasma REQUIRED)
find_package(KF6 ${KF6_MIN_VERSION} REQUIRED COMPONENTS Package)

add_definitions(-DTRANSLATION_DOMAIN=\"qdrnt-widgets\")

add_subdirectory(launcher)
add_subdirectory(notes)
add_subdirectory(numlock)
add_subdirectory(overview)
add_subdirectory(sensors)
add_subdirectory(shortcuts)
add_subdirectory(timer)
add_subdirectory(trash)
add_subdirectory(weather)

# QML compiled to C++ calls private functions of Qt, and Qt refuses the widget when one of them is gone after an update
set_target_properties(org.qdrnt.launcher org.qdrnt.notes org.qdrnt.numlock org.qdrnt.overview org.qdrnt.shortcuts
    org.qdrnt.timer org.qdrnt.trash org.qdrnt.weather qdrnt-shortcuts
    PROPERTIES QT_QMLCACHEGEN_ARGUMENTS "--only-bytecode")
