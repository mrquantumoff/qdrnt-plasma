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
