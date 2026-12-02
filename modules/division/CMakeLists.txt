add_library(reaper_division STATIC
    src/division.c
    include/reaper/division.h
)

target_include_directories(reaper_division
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(reaper_division PUBLIC c_std_17)
set_target_properties(reaper_division PROPERTIES
    C_STANDARD 17
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON
)
