find_package(Qt6 ${QT_MIN_VERSION} REQUIRED COMPONENTS Test Quick QuickControls2)
enable_testing()

# the plugin has to be in a folder called styles/, and not the installed one
set(plugins ${CMAKE_CURRENT_BINARY_DIR}/plugins)
foreach(test glazetest quickglazetest)
    add_executable(${test} ${test}.cpp)
    target_include_directories(${test} PRIVATE ${CMAKE_SOURCE_DIR}/style)
    target_link_libraries(${test} Qt6::Widgets Qt6::Quick Qt6::QuickControls2 Qt6::Test)
    add_dependencies(${test} qdrnt6)
    add_custom_command(TARGET ${test} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory ${plugins}/styles
        COMMAND ${CMAKE_COMMAND} -E create_symlink $<TARGET_FILE:qdrnt6> ${plugins}/styles/$<TARGET_FILE_NAME:qdrnt6>)
    add_test(NAME ${test} COMMAND ${test})
    set_tests_properties(${test} PROPERTIES ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;QT_QPA_PLATFORMTHEME=;QT_PLUGIN_PATH=${plugins};XDG_CONFIG_HOME=${CMAKE_CURRENT_BINARY_DIR}/config-${test}")
endforeach()

add_test(NAME quickglazetest-software COMMAND quickglazetest paintsNoControlAgain)
get_test_property(quickglazetest ENVIRONMENT environment)
set_tests_properties(quickglazetest-software PROPERTIES ENVIRONMENT "${environment};QT_QUICK_BACKEND=software")
