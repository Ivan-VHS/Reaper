cmake_minimum_required(VERSION 3.16)
project(Reaper VERSION 0.2.0 LANGUAGES C)
set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
option(REAPER_BUILD_TESTS "Build native C tests" ON)
if(MSVC)
 add_compile_options(/utf-8)
endif()
add_library(reaper_core STATIC src/lexer.c src/ir.c src/parser.c src/ast_json.c src/optimizer.c src/lower.c src/evolution.c src/token_catalog.c)
target_include_directories(reaper_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
if(MSVC)
 add_compile_options(/utf-8)
endif()
add_library(reaper_core STATIC src/lexer.c src/ir.c src/parser.c src/ast_json.c src/optimizer.c src/lower.c src/evolution.c src/token_catalog.c src/division.c src/selfhood.c)
target_include_directories(reaper_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(reaper_core PROPERTIES POSITION_INDEPENDENT_CODE ON)

add_library(reaper_ffi SHARED src/ffi.c)
target_link_libraries(reaper_ffi PRIVATE reaper_core)
target_include_directories(reaper_ffi PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_definitions(reaper_ffi PRIVATE REAPER_FFI_BUILD INTERFACE REAPER_FFI_USE)
set_target_properties(reaper_ffi PROPERTIES VERSION 1.0.0 SOVERSION 1)
if(MSVC)
 add_compile_options(/utf-8)
endif()
add_subdirectory(modules/division)

function(reaper_add_source_module target)
    add_library(${target} OBJECT ${ARGN})
    target_include_directories(${target} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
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
    src/locale_tag.c
    src/linguistic_system.c
)

reaper_add_source_module(reaper_system_contract_objects
    src/capability_suite.c
    src/hardware.c
    src/system_features.c
)

reaper_add_source_module(reaper_architecture_services_objects
    src/evolution.c
    src/command_palette.c
    src/lineage.c
    src/architecture.c
    src/snapshot_audit.c
)

# Keep the historical public target while compiling each responsibility group
# as an independent CMake object target. This preserves link semantics during
# the first decomposition increment; static-library extraction follows symbol
# dependency verification.
add_library(reaper_core STATIC
    $<TARGET_OBJECTS:reaper_frontend_objects>
    $<TARGET_OBJECTS:reaper_ir_objects>
    $<TARGET_OBJECTS:reaper_language_services_objects>
    $<TARGET_OBJECTS:reaper_system_contract_objects>
    $<TARGET_OBJECTS:reaper_architecture_services_objects>
)
target_include_directories(reaper_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(reaper_core PUBLIC reaper_division)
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
target_link_libraries(reaper-c PRIVATE reaper_core reaper_ffi)
if(REAPER_BUILD_TESTS)
 enable_testing()
 add_executable(reaper-operator-tests tests/test_operators.c)
 target_link_libraries(reaper-operator-tests PRIVATE reaper_core)
 add_test(NAME native-operator-registry COMMAND reaper-operator-tests)
 add_executable(reaper-lexer-tests tests/test_lexer.c)
 target_link_libraries(reaper-lexer-tests PRIVATE reaper_core)
 add_test(NAME native-lexer COMMAND reaper-lexer-tests)
 add_executable(reaper-parser-tests tests/test_parser.c)
 target_link_libraries(reaper-parser-tests PRIVATE reaper_core)
 add_test(NAME native-parser COMMAND reaper-parser-tests)
 add_executable(reaper-ir-tests tests/test_ir.c)
 target_link_libraries(reaper-ir-tests PRIVATE reaper_core)
 add_test(NAME native-ir COMMAND reaper-ir-tests)
 add_executable(reaper-godra-tests tests/test_godra.c)
 target_link_libraries(reaper-godra-tests PRIVATE reaper_core)
 add_test(NAME native-godra-language COMMAND reaper-godra-tests)
 add_executable(reaper-parser-tests tests/test_parser.c)
 target_link_libraries(reaper-parser-tests PRIVATE reaper_core)
 add_test(NAME native-parser COMMAND reaper-parser-tests)
 add_executable(reaper-optimizer-tests tests/test_optimizer.c)
 target_link_libraries(reaper-optimizer-tests PRIVATE reaper_core)
 add_test(NAME native-optimizer COMMAND reaper-optimizer-tests)
 add_executable(reaper-lower-tests tests/test_lower.c)
 target_link_libraries(reaper-lower-tests PRIVATE reaper_core)
 add_test(NAME native-lowering COMMAND reaper-lower-tests)
 add_executable(reaper-token-catalog-tests tests/test_token_catalog.c)
 target_link_libraries(reaper-token-catalog-tests PRIVATE reaper_core)
 add_test(NAME native-token-catalog COMMAND reaper-token-catalog-tests)
 add_executable(reaper-evolution-tests tests/test_evolution.c)
 target_link_libraries(reaper-evolution-tests PRIVATE reaper_core)
 add_test(NAME native-evolution COMMAND reaper-evolution-tests)
 add_executable(reaper-division-tests tests/test_division.c)
 target_link_libraries(reaper-division-tests PRIVATE reaper_core)
 add_test(NAME native-division COMMAND reaper-division-tests)
 add_executable(reaper-selfhood-tests tests/test_selfhood.c)
 target_link_libraries(reaper-selfhood-tests PRIVATE reaper_core)
 add_test(NAME native-selfhood COMMAND reaper-selfhood-tests)
 add_executable(reaper-ffi-tests tests/test_ffi.c)
 target_link_libraries(reaper-ffi-tests PRIVATE reaper_ffi)
 add_test(NAME native-ffi-runtime COMMAND reaper-ffi-tests)
 add_test(NAME native-cli-eval COMMAND reaper-c --eval "6 * 7")
 set_tests_properties(native-cli-eval PROPERTIES PASS_REGULAR_EXPRESSION "42")
 add_test(NAME native-cli-run COMMAND reaper-c --run ${CMAKE_CURRENT_SOURCE_DIR}/examples/native_expression.rpr)
 set_tests_properties(native-cli-run PROPERTIES PASS_REGULAR_EXPRESSION "27")
 find_package(Python3 COMPONENTS Interpreter)
 if(Python3_Interpreter_FOUND)
  add_test(NAME python-token-catalog COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_token_catalog.py)
  add_test(NAME python-self-hosting-bootstrap COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_self_hosting.py)
  add_test(NAME generated-token-catalog COMMAND ${Python3_EXECUTABLE} tools/generate_token_catalog.py --check)
  add_test(NAME python-patch-pipeline COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_patch_pipeline.py)
  add_test(NAME python-feature-registry COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_feature_registry.py)
  add_test(NAME python-self-hosting-bootstrap COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_self_hosting.py)
  add_test(NAME most-feature-registry COMMAND ${Python3_EXECUTABLE} tools/validate_features.py language/features.json)
  add_test(NAME most-combinatorial-matrix COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_most_matrix.py)
  add_test(NAME most-combinatorial-matrix-data COMMAND ${Python3_EXECUTABLE} tools/validate_most_matrix.py language/most_matrix_20x20.json)
  add_test(NAME systems-language-matrix COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_systems_languages.py)
  add_test(NAME systems-ecosystem-matrix COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_systems_ecosystems.py)
  add_test(NAME python-extended-runtime COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_extended_runtime.py)
  add_test(NAME python-embedded-c COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_embedded.py)
  add_test(NAME python-extended-metrics COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_metric_extensions.py)
  add_test(NAME python-native-ffi COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_native.py)
  add_test(NAME python-embedded-ffi COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_embedded_ffi.py)
  add_test(NAME python-noo-tah-bridge COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_noo_tah.py)
  add_test(NAME bootstrap-reproducibility-preflight COMMAND ${Python3_EXECUTABLE} scripts/bootstrap_check.py --compiler $<TARGET_FILE:reaper-c> --source ${CMAKE_CURRENT_SOURCE_DIR}/examples/hello.rpr)
  set_tests_properties(python-token-catalog generated-token-catalog python-self-hosting-bootstrap python-patch-pipeline python-feature-registry most-feature-registry most-combinatorial-matrix most-combinatorial-matrix-data systems-language-matrix python-extended-runtime python-extended-metrics python-native-ffi python-embedded-ffi python-noo-tah-bridge bootstrap-reproducibility-preflight PROPERTIES WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
 endif()
endif()
install(TARGETS reaper-c reaper_ffi RUNTIME DESTINATION bin LIBRARY DESTINATION lib ARCHIVE DESTINATION lib)
install(FILES include/reaper/ffi.h include/reaper/selfhood.h DESTINATION include/reaper)
