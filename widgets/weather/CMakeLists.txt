plasma_add_applet(org.qdrnt.weather
    QML_SOURCES config.qml main.qml AlertCard.qml CompactRepresentation.qml ConfigGeneral.qml DaysView.qml FullRepresentation.qml HoursView.qml Location.qml Weather.qml
    RESOURCES main.xml
    GENERATE_APPLET_CLASS
)
ecm_target_qml_sources(org.qdrnt.weather SOURCES code/meteo.js PATH code)
install(FILES qdrnt_weather.notifyrc DESTINATION ${KDE_INSTALL_KNOTIFYRCDIR})
