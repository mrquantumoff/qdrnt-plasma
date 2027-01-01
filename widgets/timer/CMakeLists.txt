plasma_add_applet(org.qdrnt.timer
    QML_SOURCES config.qml main.qml CompactRepresentation.qml ConfigGeneral.qml FullRepresentation.qml RoundButton.qml TimeEdit.qml
    CPP_SOURCES command.h
    RESOURCES main.xml
    GENERATE_APPLET_CLASS
)
target_link_libraries(org.qdrnt.timer PRIVATE Qt6::Core Qt6::Qml)
install(FILES qdrnt_timer.notifyrc DESTINATION ${KDE_INSTALL_KNOTIFYRCDIR})
