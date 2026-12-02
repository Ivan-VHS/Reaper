cmake_minimum_required(VERSION 3.16)
project(Reaper VERSION 0.2.0 LANGUAGES C)
set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
option(REAPER_BUILD_TESTS "Build native C tests" ON)
if(MSVC)
 add_compile_options(/utf-8)
endif()
if(MSVC)
 add_compile_options(/utf-8)
endif()
add_subdirectory(modules/division)

function(reaper_add_source_module target)
    add_library(${target} OBJECT ${ARGN})
    target_include_directories(${target} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
    set_target_properties(${target} PROPERTIES POSITION_INDEPENDENT_CODE ON)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
endfunction()

reaper_add_source_module(reaper_frontend_objects
    src/lexer.c
    src/parser.c
    src/token_catalog.c
    src/ast_json.c
)

reaper_add_source_module(reaper_ir_objects
    src/ir.c
    src/optimizer.c
    src/lower.c
)

reaper_add_source_module(reaper_language_services_objects
    src/godra.c
    src/music_genre.c
    src/linguistic_system.c
)

reaper_add_source_module(reaper_architecture_services_objects
    src/command_palette.c
)

# Keep the historical public target while compiling each responsibility group
# as an independent CMake object target. This preserves link semantics during
# the first decomposition increment; static-library extraction follows symbol
# dependency verification.
# Static leaves extracted from the broader object groups after verifying their
# public-header and symbol dependencies. The aggregate remains a compatibility target.
add_library(reaper_locale_tag STATIC src/locale_tag.c)
target_include_directories(reaper_locale_tag PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_library(reaper_capability_suite STATIC src/capability_suite.c)
target_include_directories(reaper_capability_suite PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
if(UNIX)
    target_link_libraries(reaper_capability_suite PUBLIC m)
endif()

add_library(reaper_hardware STATIC src/hardware.c)
target_include_directories(reaper_hardware PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_library(reaper_system_features STATIC src/system_features.c)
target_include_directories(reaper_system_features PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_library(reaper_evolution STATIC src/evolution.c)
target_include_directories(reaper_evolution PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_library(reaper_lineage STATIC src/lineage.c)
target_include_directories(reaper_lineage PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_library(reaper_architecture STATIC src/architecture.c)
target_include_directories(reaper_architecture PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_library(reaper_snapshot_audit STATIC src/snapshot_audit.c)
target_include_directories(reaper_snapshot_audit PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

set(_reaper_static_leaf_targets
    reaper_locale_tag reaper_capability_suite reaper_hardware
    reaper_system_features reaper_evolution reaper_lineage
    reaper_architecture reaper_snapshot_audit
)
set_target_properties(${_reaper_static_leaf_targets} PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    foreach(target IN LISTS _reaper_static_leaf_targets)
        target_compile_options(${target} PRIVATE /W4)
    endforeach()
else()
    foreach(target IN LISTS _reaper_static_leaf_targets)
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endforeach()
endif()

add_library(reaper_core STATIC
    $<TARGET_OBJECTS:reaper_frontend_objects>
    $<TARGET_OBJECTS:reaper_ir_objects>
    $<TARGET_OBJECTS:reaper_language_services_objects>
    $<TARGET_OBJECTS:reaper_architecture_services_objects>
)
target_include_directories(reaper_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(reaper_core PUBLIC reaper_division reaper_locale_tag reaper_capability_suite reaper_hardware reaper_system_features reaper_evolution reaper_lineage reaper_architecture reaper_snapshot_audit)
if(UNIX)
 target_link_libraries(reaper_core PUBLIC m)
endif()

# The static core is also linked into the optional shared ABI bridge.
set_target_properties(reaper_core PROPERTIES POSITION_INDEPENDENT_CODE ON)


add_library(reaper_system STATIC src/system.c)
target_include_directories(reaper_system PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
if(MSVC)
 target_compile_options(reaper_system PRIVATE /W4)
else()
 target_compile_options(reaper_system PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_library(reaper_intrinsics STATIC src/intrinsics.c)
target_include_directories(reaper_intrinsics PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(reaper_intrinsics PUBLIC reaper_system)
if(MSVC)
 target_compile_options(reaper_intrinsics PRIVATE /W4)
else()
 target_compile_options(reaper_intrinsics PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_library(reaper_dabi64_desktop STATIC src/dabi64_desktop.c)
target_include_directories(reaper_dabi64_desktop PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(reaper_dabi64_desktop PUBLIC reaper_system)
if(MSVC)
 target_compile_options(reaper_dabi64_desktop PRIVATE /W4)
else()
 target_compile_options(reaper_dabi64_desktop PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_library(reaper_ffi STATIC src/ffi.c)
target_include_directories(reaper_ffi PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(reaper_ffi PUBLIC reaper_core)
if(MSVC)
 target_compile_options(reaper_ffi PRIVATE /W4)
else()
 target_compile_options(reaper_ffi PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Shared ABI for opt-in host bridges such as OPlague's explicit-path ctypes adapter.
add_library(reaper_ffi_shared SHARED src/ffi.c)
target_include_directories(reaper_ffi_shared PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(reaper_ffi_shared PRIVATE reaper_core)
set_target_properties(reaper_ffi_shared PROPERTIES
 OUTPUT_NAME reaper_ffi
 WINDOWS_EXPORT_ALL_SYMBOLS ON
)
if(MSVC)
 target_compile_options(reaper_ffi_shared PRIVATE /W4)
else()
 target_compile_options(reaper_ffi_shared PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()
# Warnings are applied to the object modules where compilation occurs.
add_executable(reaper-c src/main.c)
target_link_libraries(reaper-c PRIVATE reaper_core)
add_executable(reaper-godra src/godra_cli.c)
target_link_libraries(reaper-godra PRIVATE reaper_core)
if(REAPER_BUILD_TESTS)
 enable_testing()
 add_executable(reaper-lexer-tests tests/test_lexer.c)
 target_link_libraries(reaper-lexer-tests PRIVATE reaper_frontend_objects)
 add_test(NAME native-lexer COMMAND reaper-lexer-tests)
 add_executable(reaper-locale-tag-tests tests/test_locale_tag.c)
 target_link_libraries(reaper-locale-tag-tests PRIVATE reaper_locale_tag)
 add_test(NAME native-locale-tag COMMAND reaper-locale-tag-tests)
 add_executable(reaper-ir-tests tests/test_ir.c)
 target_link_libraries(reaper-ir-tests PRIVATE reaper_ir_objects)
 add_test(NAME native-ir COMMAND reaper-ir-tests)
 add_executable(reaper-godra-tests tests/test_godra.c)
 target_link_libraries(reaper-godra-tests PRIVATE reaper_language_services_objects)
 add_test(NAME native-godra-language COMMAND reaper-godra-tests)
 add_executable(reaper-parser-tests tests/test_parser.c)
 target_link_libraries(reaper-parser-tests PRIVATE reaper_frontend_objects)
 add_test(NAME native-parser COMMAND reaper-parser-tests)
 add_executable(reaper-optimizer-tests tests/test_optimizer.c)
 target_link_libraries(reaper-optimizer-tests PRIVATE reaper_ir_objects)
 add_test(NAME native-optimizer COMMAND reaper-optimizer-tests)
 add_executable(reaper-lower-tests tests/test_lower.c)
 target_link_libraries(reaper-lower-tests PRIVATE reaper_ir_objects)
 add_test(NAME native-lowering COMMAND reaper-lower-tests)
 add_executable(reaper-token-catalog-tests tests/test_token_catalog.c)
 target_link_libraries(reaper-token-catalog-tests PRIVATE reaper_frontend_objects)
 add_test(NAME native-token-catalog COMMAND reaper-token-catalog-tests)
 add_executable(reaper-linguistic-system-tests tests/test_linguistic_system.c)
 target_link_libraries(reaper-linguistic-system-tests PRIVATE reaper_language_services_objects)
 add_test(NAME native-linguistic-system COMMAND reaper-linguistic-system-tests)
 add_executable(reaper-evolution-tests tests/test_evolution.c)
 target_link_libraries(reaper-evolution-tests PRIVATE reaper_evolution)
 add_test(NAME native-evolution COMMAND reaper-evolution-tests)
 add_executable(reaper-division-tests tests/test_division.c)
 target_link_libraries(reaper-division-tests PRIVATE reaper_division)
 add_test(NAME native-division COMMAND reaper-division-tests)
 add_executable(reaper-capability-tests tests/test_capability_suite.c)
 target_link_libraries(reaper-capability-tests PRIVATE reaper_capability_suite)
 add_test(NAME native-capabilities COMMAND reaper-capability-tests)
 add_executable(reaper-hardware-tests tests/test_hardware.c)
 target_link_libraries(reaper-hardware-tests PRIVATE reaper_hardware)
 add_test(NAME native-hardware COMMAND reaper-hardware-tests)

 add_executable(reaper-system-tests tests/test_system.c)
 target_link_libraries(reaper-system-tests PRIVATE reaper_system)
 add_test(NAME native-system-abi COMMAND reaper-system-tests)

 add_executable(reaper-intrinsic-tests tests/test_intrinsics.c)
 target_link_libraries(reaper-intrinsic-tests PRIVATE reaper_intrinsics)
 add_test(NAME native-intrinsic-backend COMMAND reaper-intrinsic-tests)

 add_executable(reaper-dabi64-desktop-tests tests/test_dabi64_desktop.c)
 target_link_libraries(reaper-dabi64-desktop-tests PRIVATE reaper_dabi64_desktop)
 add_test(NAME native-dabi64-desktop-abi COMMAND reaper-dabi64-desktop-tests)

 add_executable(reaper-command-palette-tests tests/test_command_palette.c)
 target_link_libraries(reaper-command-palette-tests PRIVATE reaper_architecture_services_objects)
 add_test(NAME native-command-palette COMMAND reaper-command-palette-tests)
 add_executable(reaper-lineage-tests tests/test_lineage.c)
 target_link_libraries(reaper-lineage-tests PRIVATE reaper_lineage)
 add_test(NAME native-data-lineage COMMAND reaper-lineage-tests)

 add_executable(reaper-music-genre-tests tests/test_music_genre.c)
 target_link_libraries(reaper-music-genre-tests PRIVATE reaper_frontend_objects reaper_language_services_objects)
 add_test(NAME native-music-genre COMMAND reaper-music-genre-tests)

 add_executable(reaper-architecture-tests tests/test_architecture.c)
 target_link_libraries(reaper-architecture-tests PRIVATE reaper_architecture)
 add_test(NAME native-architecture-registry COMMAND reaper-architecture-tests)

 add_executable(reaper-snapshot-audit-tests tests/test_snapshot_audit.c)
 target_link_libraries(reaper-snapshot-audit-tests PRIVATE reaper_snapshot_audit)
 add_test(NAME native-snapshot-audit COMMAND reaper-snapshot-audit-tests)

 add_executable(reaper-system-feature-tests tests/test_system_features.c)
 target_link_libraries(reaper-system-feature-tests PRIVATE reaper_system_features)
 add_test(NAME native-system-features COMMAND reaper-system-feature-tests)

 add_executable(reaper-ffi-tests tests/test_ffi.c)
 target_link_libraries(reaper-ffi-tests PRIVATE reaper_ffi)
 add_test(NAME native-ffi-abi COMMAND reaper-ffi-tests)
 find_package(Python3 COMPONENTS Interpreter)
 if(Python3_Interpreter_FOUND)
  add_test(NAME python-token-catalog COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_token_catalog.py)
  add_test(NAME python-atomic-quantum COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_atomic_quantum.py)
  add_test(NAME python-self-hosting-bootstrap COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_self_hosting.py)
  add_test(NAME generated-token-catalog COMMAND ${Python3_EXECUTABLE} tools/generate_token_catalog.py --check)
  add_test(NAME python-patch-pipeline COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_patch_pipeline.py)
  add_test(NAME python-feature-registry COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_feature_registry.py)
  add_test(NAME python-workframe-autoscaling COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_workframe_autoscaling.py)
  add_test(NAME most-feature-registry COMMAND ${Python3_EXECUTABLE} tools/validate_features.py language/features.json)
  add_test(NAME most-combinatorial-matrix COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_most_matrix.py)
  add_test(NAME most-combinatorial-matrix-data COMMAND ${Python3_EXECUTABLE} tools/validate_most_matrix.py language/most_matrix_20x20.json)
  add_test(NAME systems-language-matrix COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_systems_languages.py)
  add_test(NAME python-extended-runtime COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_extended_runtime.py)
  add_test(NAME python-extended-metrics COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_metric_extensions.py)
  add_test(NAME python-native-ffi COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_native.py)
  add_test(NAME python-embedded-ffi COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_embedded_ffi.py)
  add_test(NAME python-noo-tah-bridge COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_noo_tah.py)
  add_test(NAME bootstrap-reproducibility-preflight COMMAND ${Python3_EXECUTABLE} scripts/bootstrap_check.py --compiler $<TARGET_FILE:reaper-c> --source ${CMAKE_CURRENT_SOURCE_DIR}/examples/hello.rpr)
  set_tests_properties(python-token-catalog python-atomic-quantum generated-token-catalog python-self-hosting-bootstrap python-patch-pipeline python-feature-registry python-workframe-autoscaling most-feature-registry most-combinatorial-matrix most-combinatorial-matrix-data systems-language-matrix python-extended-runtime python-extended-metrics python-native-ffi python-embedded-ffi python-noo-tah-bridge bootstrap-reproducibility-preflight PROPERTIES WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
 endif()
endif()
install(TARGETS reaper-c reaper-godra RUNTIME DESTINATION bin)
install(TARGETS reaper_ffi ARCHIVE DESTINATION lib)
install(TARGETS reaper_ffi_shared
 LIBRARY DESTINATION lib
 RUNTIME DESTINATION bin
 ARCHIVE DESTINATION lib
)
install(TARGETS reaper_system ARCHIVE DESTINATION lib)
install(TARGETS reaper_intrinsics ARCHIVE DESTINATION lib)
install(TARGETS reaper_dabi64_desktop ARCHIVE DESTINATION lib)
install(FILES include/reaper/ffi.h include/reaper/system.h include/reaper/intrinsics.h include/reaper/dabi64_desktop.h include/reaper/architecture.h include/reaper/snapshot_audit.h include/reaper/system_features.h include/reaper/godra.h include/reaper/locale_tag.h include/reaper/linguistic_system.h DESTINATION include/reaper)
