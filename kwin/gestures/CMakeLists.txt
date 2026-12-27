qdrnt_add_effect(qdrnt_gestures
    gestures.cpp
    fingers.cpp
    desktops.cpp
    overview.cpp
    apps.cpp
    overview.qrc
)
target_link_libraries(qdrnt_gestures PRIVATE KF6::Service KF6::KIOGui)
qt_add_shaders(qdrnt_gestures "gestures_shaders" PREFIX "/qdrnt/gestures" FILES glass.vert glass.frag)
