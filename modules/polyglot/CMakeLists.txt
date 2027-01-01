add_library(reaper_polyglot STATIC
    src/polyglot.c
    src/provider_transport.c
    include/reaper/polyglot.h
    include/reaper/provider_transport.h
)

target_include_directories(reaper_polyglot
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(reaper_polyglot PUBLIC c_std_17)
set_target_properties(reaper_polyglot PROPERTIES
    C_STANDARD 17
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON
)

if(MSVC)
    target_compile_options(reaper_polyglot PRIVATE /W4)
else()
    target_compile_options(reaper_polyglot PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
endif()
