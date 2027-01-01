set_source_files_properties(Entries.qml ActionMenu.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

plasma_add_applet(org.qdrnt.launcher
    QML_SOURCES
        config.qml
        main.qml
        ActionMenu.qml
        AppsPage.qml
        Catalog.qml
        CompactButton.qml
        ConfigGeneral.qml
        Entries.qml
        FavoritesPage.qml
        FullRepresentation.qml
        Header.qml
        LauncherItem.qml
        LauncherPage.qml
        Pages.qml
        Results.qml
        ResultsPage.qml
        SectionHeader.qml
        SessionButton.qml
    RESOURCES
        main.xml
    GENERATE_APPLET_CLASS
)
ecm_target_qml_sources(org.qdrnt.launcher SOURCES code/tools.js PATH code)
