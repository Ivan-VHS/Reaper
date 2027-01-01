cmake_minimum_required(VERSION 3.16)
project(reaper_ril_bridge C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_library(reaper_ril_bridge STATIC reaper_ril_bridge.c)
target_include_directories(reaper_ril_bridge PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(reaper_ril_bridge PUBLIC c_std_17)
if(MSVC)
  target_compile_options(reaper_ril_bridge PRIVATE /W4)
else()
  target_compile_options(reaper_ril_bridge PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

option(REAPER_RIL_BUILD_SMOKE_TEST "Build tests for the Reaper RIL bridge" OFF)
if(REAPER_RIL_BUILD_SMOKE_TEST)
  enable_testing()

  add_executable(reaper_ril_bridge_contract_tests bridge_contract_test.c)
  target_link_libraries(reaper_ril_bridge_contract_tests PRIVATE reaper_ril_bridge)
  add_test(NAME reaper_ril_bridge_contracts COMMAND reaper_ril_bridge_contract_tests)

  add_executable(reaper_ril_bridge_smoke smoke_test.c)
  target_link_libraries(reaper_ril_bridge_smoke PRIVATE reaper_ril_bridge)
  add_test(
    NAME reaper_ril_bridge_cli_smoke
    COMMAND reaper_ril_bridge_smoke
      rilc
      ${CMAKE_CURRENT_SOURCE_DIR}/../../examples/add.ril
      ${CMAKE_CURRENT_BINARY_DIR}/reaper-ril-add.o
  )
endif()

install(TARGETS reaper_ril_bridge ARCHIVE DESTINATION lib)
install(FILES reaper_ril_bridge.h DESTINATION include)
