################# includes #################
include_directories(
  animations
  debug
)

include_directories(${CMAKE_SOURCE_DIR}/common)
include_directories(${CMAKE_BINARY_DIR}/common)

################# configuration #################
configure_file(config-qdrnt.h.cmake ${CMAKE_CURRENT_BINARY_DIR}/config-qdrnt.h )

########### next target ###############
set(qdrnt_PART_SRCS
    animations/qdrntanimation.cpp
    animations/qdrntanimations.cpp
    animations/qdrntanimationdata.cpp
    animations/qdrntbaseengine.cpp
    animations/qdrntbusyindicatordata.cpp
    animations/qdrntbusyindicatorengine.cpp
    animations/qdrntdialdata.cpp
    animations/qdrntdialengine.cpp
    animations/qdrntenabledata.cpp
    animations/qdrntframeclock.cpp
    animations/qdrntgenericdata.cpp
    animations/qdrntheaderviewdata.cpp
    animations/qdrntheaderviewengine.cpp
    animations/qdrntlastframe.cpp
    animations/qdrntrowengine.cpp
    animations/qdrntscrollbardata.cpp
    animations/qdrntscrollbarengine.cpp
    animations/qdrntseethrough.cpp
    animations/qdrntslideengine.cpp
    animations/qdrntspinboxengine.cpp
    animations/qdrntspinboxdata.cpp
    animations/qdrntstackedwidgetdata.cpp
    animations/qdrntstackedwidgetengine.cpp
    animations/qdrnttabbarengine.cpp
    animations/qdrnttabbardata.cpp
    animations/qdrnttoolboxengine.cpp
    animations/qdrntwidgetstateengine.cpp
    animations/qdrntwidgetstatedata.cpp
    debug/qdrntwidgetexplorer.cpp
    qdrntaddeventfilter.cpp
    qdrntblurhelper.cpp
    qdrntdolphinmotion.cpp
    qdrntfocusframe.cpp
    qdrntframeshadow.cpp
    qdrntglaze.cpp
    qdrntglazewidgets.cpp
    qdrnthelper.cpp
    qdrntmdiwindowshadow.cpp
    qdrntmnemonics.cpp
    qdrntpropertynames.cpp
    qdrntshadowhelper.cpp
    qdrntsplitterproxy.cpp
    qdrntstyle.cpp
    qdrntstyleplugin.cpp
    qdrnttileset.cpp
    qdrntwindowmanager.cpp
    qdrnttoolsareamanager.cpp
)

kconfig_add_kcfg_files(qdrnt_PART_SRCS ../decoration/qdrntsettings.kcfgc)
kconfig_add_kcfg_files(qdrnt_PART_SRCS qdrntstyleconfigdata.kcfgc)


add_library(qdrnt${QT_MAJOR_VERSION} MODULE ${qdrnt_PART_SRCS})

ecm_qt_declare_logging_category(qdrnt${QT_MAJOR_VERSION}
    HEADER
        qdrnt_logging.h
    IDENTIFIER
        QDRNT
    CATEGORY_NAME
        qdrnt${QT_MAJOR_VERSION}
    DEFAULT_SEVERITY
        Warning
)

find_package(Qt${QT_MAJOR_VERSION} REQUIRED COMPONENTS WidgetsPrivate)
target_link_libraries(qdrnt${QT_MAJOR_VERSION}
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Gui
    Qt${QT_MAJOR_VERSION}::Widgets
    Qt${QT_MAJOR_VERSION}::WidgetsPrivate
)

if(HAVE_QTDBUS)
    target_link_libraries(qdrnt${QT_MAJOR_VERSION}
        Qt${QT_MAJOR_VERSION}::DBus
    )
endif()

if( QDRNT_HAVE_QTQUICK )
    find_package(Qt${QT_MAJOR_VERSION} REQUIRED COMPONENTS QuickPrivate QuickWidgets)
    target_link_libraries(qdrnt${QT_MAJOR_VERSION} 
        Qt${QT_MAJOR_VERSION}::Quick
        Qt${QT_MAJOR_VERSION}::QuickPrivate
        Qt${QT_MAJOR_VERSION}::QuickWidgets
        KF${QT_MAJOR_VERSION}::CoreAddons
    )
    # the springs the KWin effects share with the content motion
    target_include_directories(qdrnt${QT_MAJOR_VERSION} PRIVATE ${CMAKE_SOURCE_DIR}/kwin/common)
    target_sources(qdrnt${QT_MAJOR_VERSION} PRIVATE qdrntapplets.cpp qdrnttaskindicators.cpp)
    set(qdrnt_QML qml/Calendar.qml qml/Cover.qml qml/Title.qml qml/TrayOverview.qml qml/TrayRow.qml qml/Chevron.qml qml/TrayVolume.qml qml/TrayBrightness.qml qml/TaskIndicator.qml qml/Dock.qml qml/DockBadge.qml qml/DockLight.qml qml/Spring.qml)
    foreach(file qml/StackMotion.qml qml/ListMotion.qml qml/LiftedCard.qml qml/TrayMotion.qml qml/KickoffMotion.qml)
        if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${file})
            list(APPEND qdrnt_QML ${file})
        endif()
    endforeach()
    foreach(file qdrntcontentmotion.cpp qdrntorigin.cpp)
        if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${file})
            target_sources(qdrnt${QT_MAJOR_VERSION} PRIVATE ${file})
        endif()
    endforeach()
    target_sources(qdrnt${QT_MAJOR_VERSION} PRIVATE qdrntglazequick.cpp)
    qt6_add_shaders(qdrnt${QT_MAJOR_VERSION} "qdrnt_shaders" BATCHABLE PREFIX "/qdrnt" FILES shaders/glaze.vert shaders/glaze.frag)
    qt6_add_shaders(qdrnt${QT_MAJOR_VERSION} "qdrnt_dock_shaders" PREFIX "/qdrnt" FILES shaders/docklight.frag)
    qt6_add_resources(qdrnt${QT_MAJOR_VERSION} qdrnt_qml PREFIX /qdrnt BASE qml FILES ${qdrnt_QML})
endif()

target_link_libraries(qdrnt${QT_MAJOR_VERSION}
    KF${QT_MAJOR_VERSION}::CoreAddons
    KF${QT_MAJOR_VERSION}::ConfigCore
    KF${QT_MAJOR_VERSION}::ConfigGui
    KF${QT_MAJOR_VERSION}::GuiAddons
    KF${QT_MAJOR_VERSION}::IconThemes
    KF${QT_MAJOR_VERSION}::WindowSystem
)

if(QT_MAJOR_VERSION STREQUAL "5")
    target_link_libraries(qdrnt5 KF5::ConfigWidgets)
else()
    target_link_libraries(qdrnt6 KF6::ColorScheme)
endif()

target_link_libraries(qdrnt${QT_MAJOR_VERSION} qdrntcommon${QT_MAJOR_VERSION})

if(KF${QT_MAJOR_VERSION}FrameworkIntegration_FOUND)
    target_link_libraries(qdrnt${QT_MAJOR_VERSION}  KF${QT_MAJOR_VERSION}::Style)
endif()


if (WIN32)
    # As stated in https://docs.microsoft.com/en-us/cpp/c-runtime-library/math-constants M_PI only gets defined
    # when if _USE_MATH_DEFINES is defined
    target_compile_definitions(qdrnt${QT_MAJOR_VERSION}  PRIVATE _USE_MATH_DEFINES _BSD_SOURCE)
endif()


########### install files ###############
install(TARGETS qdrnt${QT_MAJOR_VERSION}  DESTINATION ${KDE_INSTALL_QTPLUGINDIR}/styles/)
install(FILES qdrnt.themerc  DESTINATION  ${KDE_INSTALL_DATADIR}/kstyle/themes)
install(FILES qdrnt.kcfg DESTINATION ${KDE_INSTALL_KCFGDIR})

########### subdirectories ###############

if (QT_MAJOR_VERSION EQUAL "6" AND TARGET "KF6::KCMUtils")
    add_subdirectory(config)
endif()
if (BUILD_TESTING)
    add_subdirectory(autotests)
endif()
