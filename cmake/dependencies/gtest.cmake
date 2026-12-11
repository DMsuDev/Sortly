# ==============================================================================
#  SORTLY - TEST DEPENDENCIES
# ==============================================================================
#  Description: GoogleTest, fetched on demand. Only loaded when a test target
#               is configured (SORTLY_ENABLE_UNIT_TESTS).
#
#  Copyright (c) 2026 @DMsuDev. Licensed under the MIT License.
#  See LICENSE file in the project root for full license text.
# ==============================================================================

include_guard()

include(FetchContent)
include(GoogleTest)

block(SCOPE_FOR VARIABLES POLICIES)
  set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
  set(BUILD_SHARED_LIBS OFF)

  # Match MSVC runtime settings and skip unused targets.
  set(gtest_force_shared_crt ON)
  set(BUILD_GMOCK            OFF)
  set(INSTALL_GTEST          OFF)

  FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.17.0
    GIT_SHALLOW    TRUE
    SYSTEM
    EXCLUDE_FROM_ALL
  )
  FetchContent_MakeAvailable(googletest)

endblock()
