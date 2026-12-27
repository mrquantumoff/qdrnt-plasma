qdrnt_add_effect(qdrnt_gestures
    gestures.cpp
    fingers.cpp
    desktops.cpp
    overview.cpp
    overview.qrc
)
qt_add_shaders(qdrnt_gestures "gestures_shaders" PREFIX "/qdrnt/gestures" FILES glass.vert glass.frag)
