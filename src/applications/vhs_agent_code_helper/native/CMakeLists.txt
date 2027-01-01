cmake_minimum_required(VERSION 3.16)
project(reaper_vhs_agent_host VERSION 1.0.0 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

find_package(CURL 7.85 REQUIRED)

# Prefer a shared system libcurl on Linux when available. Some build images
# expose a static /usr/local/libcurl without propagating its transitive libs
# through CURL::libcurl; selecting the distro shared object avoids that trap.
set(REAPER_CURL_TARGET CURL::libcurl)
if(UNIX AND NOT APPLE AND CMAKE_LIBRARY_ARCHITECTURE)
    find_library(REAPER_CURL_SHARED_LIBRARY
        NAMES curl
        PATHS
            "/usr/lib/${CMAKE_LIBRARY_ARCHITECTURE}"
            "/lib/${CMAKE_LIBRARY_ARCHITECTURE}"
        NO_DEFAULT_PATH
    )
    if(REAPER_CURL_SHARED_LIBRARY)
        set(REAPER_CURL_TARGET "${REAPER_CURL_SHARED_LIBRARY}")
    endif()
endif()

add_library(reaper_vhs_agent_host SHARED vhs_agent_host.c)
target_include_directories(reaper_vhs_agent_host PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(reaper_vhs_agent_host PRIVATE REAPER_CHATGPT_HOST_BUILD REAPER_VHS_AGENT_HOST_BUILD)
target_link_libraries(reaper_vhs_agent_host PRIVATE ${REAPER_CURL_TARGET})
set_target_properties(reaper_vhs_agent_host PROPERTIES
    C_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN YES
    POSITION_INDEPENDENT_CODE YES
)

if(MSVC)
    target_compile_options(reaper_vhs_agent_host PRIVATE /W4 /WX)
else()
    target_compile_options(reaper_vhs_agent_host PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(test_vhs_agent_host vhs_agent_host.c test_vhs_agent_host.c)
    target_compile_definitions(test_vhs_agent_host PRIVATE REAPER_HELPER_TESTING REAPER_CHATGPT_HOST_BUILD REAPER_VHS_AGENT_HOST_BUILD)
    target_include_directories(test_vhs_agent_host PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(test_vhs_agent_host PRIVATE ${REAPER_CURL_TARGET})
    if(MSVC)
        target_compile_options(test_vhs_agent_host PRIVATE /W4 /WX)
    else()
        target_compile_options(test_vhs_agent_host PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME vhs_agent_host_json_conformance COMMAND test_vhs_agent_host)
endif()
