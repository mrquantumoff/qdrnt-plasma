set(round_button ${CMAKE_CURRENT_SOURCE_DIR}/../timer/RoundButton.qml)
set_source_files_properties(${round_button} PROPERTIES QT_RESOURCE_ALIAS RoundButton.qml)

plasma_add_applet(org.qdrnt.media
    QML_SOURCES main.qml Player.qml Cover.qml ${round_button}
    GENERATE_APPLET_CLASS
)
