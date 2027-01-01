find_package(Qt6 ${QT_MIN_VERSION} REQUIRED COMPONENTS Test)
enable_testing()

# the plugin has to be in a folder called styles/, and not the installed one
set(plugins ${CMAKE_CURRENT_BINARY_DIR}/plugins)
add_executable(glazetest glazetest.cpp)
target_link_libraries(glazetest Qt6::Widgets Qt6::Test)
add_dependencies(glazetest qdrnt6)
add_custom_command(TARGET glazetest POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory ${plugins}/styles
    COMMAND ${CMAKE_COMMAND} -E create_symlink $<TARGET_FILE:qdrnt6> ${plugins}/styles/$<TARGET_FILE_NAME:qdrnt6>)
add_test(NAME glazetest COMMAND glazetest)
set_tests_properties(glazetest PROPERTIES ENVIRONMENT
    "QT_QPA_PLATFORM=offscreen;QT_QPA_PLATFORMTHEME=;QT_PLUGIN_PATH=${plugins};XDG_CONFIG_HOME=${CMAKE_CURRENT_BINARY_DIR}/config")
