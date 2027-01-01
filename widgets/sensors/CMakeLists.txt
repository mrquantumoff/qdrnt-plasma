# Faces for Plasma's system monitor widgets and for Plasma System Monitor, and widgets that start with them

foreach(face ring lines bars processes)
    kpackage_install_package(faces/${face} org.qdrnt.${face} sensorfaces ksysguard)
    install(FILES common/FaceTitle.qml DESTINATION ${KDE_INSTALL_DATADIR}/ksysguard/sensorfaces/org.qdrnt.${face}/contents/ui)
    if(NOT face STREQUAL processes)
        install(FILES common/Colors.qml common/ValueRow.qml DESTINATION ${KDE_INSTALL_DATADIR}/ksysguard/sensorfaces/org.qdrnt.${face}/contents/ui)
    endif()
endforeach()

foreach(preset cpu memory network disks processes)
    plasma_install_package(presets/${preset} org.qdrnt.monitor.${preset})
endforeach()
