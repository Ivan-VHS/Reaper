add_library(ivhs_framework_scale3 STATIC
    src/ivhs_framework_scale3.c
)
target_include_directories(ivhs_framework_scale3 PUBLIC include)
set_target_properties(ivhs_framework_scale3 PROPERTIES
    C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(ivhs_framework_scale3 PRIVATE /W4 /sdl)
else()
    target_compile_options(ivhs_framework_scale3 PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(ivhs_framework_scale3_tests tests/test_framework_scale3.c)
    target_link_libraries(ivhs_framework_scale3_tests PRIVATE ivhs_framework_scale3)
    if(MSVC)
        target_compile_options(ivhs_framework_scale3_tests PRIVATE /UNDEBUG)
    else()
        target_compile_options(ivhs_framework_scale3_tests PRIVATE -UNDEBUG)
    endif()
    add_test(NAME ivhs-framework-scale3-contracts COMMAND ivhs_framework_scale3_tests)
endif()
