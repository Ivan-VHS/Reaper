add_library(reaper_studio_native STATIC
    ../../src/studio_shell.c
)
target_include_directories(reaper_studio_native PUBLIC
    ${PROJECT_SOURCE_DIR}/include
)
target_link_libraries(reaper_studio_native PUBLIC reaper_core reaper_ui_extent reaper_ui_spatial)
if(MSVC)
    target_compile_options(reaper_studio_native PRIVATE /W4)
else()
    target_compile_options(reaper_studio_native PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
endif()

if(REAPER_BUILD_TESTS)
    add_executable(reaper-studio-theme-tests ../../tests/test_studio_theme.c)
    target_include_directories(reaper-studio-theme-tests PRIVATE ${PROJECT_SOURCE_DIR}/include)
    add_test(NAME native-studio-theme-contract COMMAND reaper-studio-theme-tests)

    add_executable(reaper-studio-shell-tests ../../tests/test_studio_shell.c)
    target_link_libraries(reaper-studio-shell-tests PRIVATE reaper_studio_native)
    if(MSVC)
        target_compile_options(reaper-studio-shell-tests PRIVATE /W4 /UNDEBUG)
    else()
        target_compile_options(reaper-studio-shell-tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG
        )
    endif()
    add_test(NAME native-studio-shell-contract COMMAND reaper-studio-shell-tests)

    add_executable(reaper-ui-spatial-tests ../../tests/test_ui_spatial.c)
    target_link_libraries(reaper-ui-spatial-tests PRIVATE reaper_ui_spatial)
    if(MSVC)
        target_compile_options(reaper-ui-spatial-tests PRIVATE /W4 /UNDEBUG)
    else()
        target_compile_options(reaper-ui-spatial-tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG
        )
    endif()
    add_test(NAME native-ui-spatial-mesh-material-plan COMMAND reaper-ui-spatial-tests)

    add_executable(reaper-studio-spatial-renderer-tests ../../tests/test_studio_spatial_renderer.c)
    target_link_libraries(reaper-studio-spatial-renderer-tests PRIVATE reaper_ui_spatial)
    if(MSVC)
        target_compile_options(reaper-studio-spatial-renderer-tests PRIVATE /W4 /UNDEBUG)
    else()
        target_compile_options(reaper-studio-spatial-renderer-tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG
        )
    endif()
    add_test(NAME native-studio-spatial-renderer COMMAND reaper-studio-spatial-renderer-tests "${PROJECT_SOURCE_DIR}/studio/spatial_shell_scene_v1.rpr")
endif()

if(WIN32)
    add_executable(reaper-studio-native WIN32 win32_main.c)
    file(TO_CMAKE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../spatial_shell_scene_v1.rpr" SPATIAL_SCENE_FILE)
    configure_file(spatial_shell_resources.rc.in
        "${CMAKE_CURRENT_BINARY_DIR}/spatial_shell_resources.rc" @ONLY)
    target_sources(reaper-studio-native PRIVATE
        "${CMAKE_CURRENT_BINARY_DIR}/spatial_shell_resources.rc")
    target_link_libraries(reaper-studio-native PRIVATE
        reaper_studio_native
        comctl32
        comdlg32
        ole32
        shell32
        gdi32
        user32
        uuid
    )
    target_compile_definitions(reaper-studio-native PRIVATE
        UNICODE
        _UNICODE
        _CRT_SECURE_NO_WARNINGS
    )
    if(MSVC)
        target_compile_options(reaper-studio-native PRIVATE /W4 /utf-8)
    else()
        target_compile_options(reaper-studio-native PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endif()
    install(TARGETS reaper-studio-native RUNTIME DESTINATION bin)
endif()
