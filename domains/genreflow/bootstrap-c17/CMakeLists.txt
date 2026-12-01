cmake_minim_require(VERSION 3.16)
project(GENREFLOW VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_executable(genref
    src/main.c
    src/lexer.c
    src/parser.c
    src/semantic.c
    src/generator.c
    src/writer.c
)
target_include_directories(genref PRIVATE include src)
if(NOT WIN32)
    target_link_libraries(genref PRIVATE m)
endif()
if(MSVC)
    target_compile_options(genref PRIVATE /W4 /WX)
else()
    target_compile_options(genref PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

include(CTest)
if(BUILD_TESTING)
    add_test(NAME genref_conformance
             COMMAND ${CMAKE_COMMAND} -E env
                     "GENREF_BIN=$<TARGET_FILE:genref>"
                     sh "${CMAKE_CURRENT_SOURCE_DIR}/tests/run.sh")
    set_tests_properties(genreflow_conformance PROPERTIES
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
endif()
