# ==============================================================================
#  SORTLY - CORE DEPENDENCIES
# ==============================================================================
#  Description: Third-party libraries required by the core and application
#               layers. Desktop graphics dependencies live in gui.cmake.
#
#  Copyright (c) 2026 @DMsuDev. Licensed under the MIT License.
#  See LICENSE file in the project root for full license text.
# ==============================================================================

include_guard()

block(SCOPE_FOR VARIABLES POLICIES)
  set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
  set(BUILD_SHARED_LIBS OFF)

  # ----------------------------------------------------------------------------
  #  sortrace
  # ----------------------------------------------------------------------------
  set(SORTRACE_BUILD_TESTS    OFF)
  set(SORTRACE_BUILD_EXAMPLES OFF)

  add_subdirectory("${SORTLY_THIRD_PARTY_DIR}/sortrace" "${PROJECT_BINARY_DIR}/third_party/sortrace" SYSTEM EXCLUDE_FROM_ALL)

  # ----------------------------------------------------------------------------
  #  nlohmann/json (header-only)
  # ----------------------------------------------------------------------------
  add_library(nlohmann_json INTERFACE IMPORTED GLOBAL)
  target_include_directories(nlohmann_json SYSTEM INTERFACE "${SORTLY_THIRD_PARTY_DIR}/nlohmann")
  add_library(nlohmann_json::nlohmann_json ALIAS nlohmann_json)

  # ----------------------------------------------------------------------------
  #  vigil
  # ----------------------------------------------------------------------------
  set(VIGIL_INSTALL        OFF)
  set(VIGIL_BUILD_TESTS    OFF)
  set(VIGIL_BUILD_EXAMPLES OFF)
  set(VIGIL_BUILD_WARNINGS OFF)
  set(VIGIL_USE_SYSTEM_FMT OFF)

  if(SORTLY_ENABLE_EMSCRIPTEN)
    set(VIGIL_ENABLE_STACK_TRACE OFF)
    set(SPDLOG_NO_THREADS ON CACHE BOOL "" FORCE)
  endif()

  add_subdirectory("${SORTLY_THIRD_PARTY_DIR}/vigil" "${PROJECT_BINARY_DIR}/third_party/vigil" SYSTEM EXCLUDE_FROM_ALL)
  sortly_disable_third_party_warnings(vigil)

  # ----------------------------------------------------------------------------
  #  foundry
  # ----------------------------------------------------------------------------
  add_subdirectory("${SORTLY_THIRD_PARTY_DIR}/foundry" "${PROJECT_BINARY_DIR}/third_party/foundry" SYSTEM EXCLUDE_FROM_ALL)
  sortly_disable_third_party_warnings(Foundry)

endblock()
