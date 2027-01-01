find_package(KF6 ${KF6_MIN_VERSION} REQUIRED COMPONENTS CoreAddons KIO Svg)

plasma_add_applet(org.qdrnt.notes GENERATE_APPLET_CLASS
    QML_SOURCES
        qml/main.qml
        qml/NotePaper.qml
        qml/ShortcutMenuItem.qml
        qml/configAppearance.qml
        qml/configSync.qml
        qml/config.qml
    CPP_SOURCES
        abstractnoteloader.cpp
        documenthandler.cpp
        filesystemnoteloader.cpp
        markdown.cpp
        note.cpp
        noteiconengine.cpp
        notemanager.cpp
        noteshelper.cpp
    RESOURCES
        main.xml
)

target_link_libraries(org.qdrnt.notes PRIVATE
    Qt6::Quick
    KF6::CoreAddons
    KF6::Svg
    KF6::KIOCore
)
