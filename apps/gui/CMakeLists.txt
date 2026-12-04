# ==============================================================================
#  SORTLY - APPLICATION & PLATFORM TARGETS
# ==============================================================================
#  Description: Platform-agnostic core (logic, models, UI) and platform backend.
#
#  Copyright (c) 2026 @DMsuDev. Licensed under the MIT License.
#  See LICENSE file in the project root for full license text.
# ==============================================================================

include("${SORTLY_BASE_FOLDER}/cmake/dependencies/gui.cmake")

file(GLOB_RECURSE SORTLY_ALL_GUI_SRC CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
file(GLOB_RECURSE SORTLY_PLATFORM_ALL_SRC CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/platform/*.cpp")

set(SORTLY_CORE_SRC ${SORTLY_ALL_GUI_SRC})
list(REMOVE_ITEM SORTLY_CORE_SRC "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp")
list(REMOVE_ITEM SORTLY_CORE_SRC ${SORTLY_PLATFORM_ALL_SRC})

# ------------------------------------------------------------------------------
#  1. Core Library (Logic, Models, Panels, Widgets)
# ------------------------------------------------------------------------------
add_library(SortlyCore STATIC ${SORTLY_CORE_SRC})
add_library(Sortly::Core ALIAS SortlyCore)

target_include_directories(SortlyCore PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")

target_compile_definitions(SortlyCore PRIVATE
  SORTLY_VERSION_MAJOR=${PROJECT_VERSION_MAJOR}
  SORTLY_VERSION_MINOR=${PROJECT_VERSION_MINOR}
  SORTLY_VERSION_PATCH=${PROJECT_VERSION_PATCH}
  SORTLY_VERSION_PRERELEASE="${SORTLY_VERSION_PRERELEASE}"
  $<$<CONFIG:Debug>:SORTLY_DEBUG>
)

target_link_libraries(SortlyCore
  PUBLIC
    sortrace::sortrace
    Sortly::ImGui
    Sortly::ImPlot
    vigil::vigil
    Foundry::Foundry
    nlohmann_json::nlohmann_json
)

# ------------------------------------------------------------------------------
#  2. Platform Backend Library (Desktop vs Web)
# ------------------------------------------------------------------------------
if(EMSCRIPTEN)
  file(GLOB_RECURSE SORTLY_BACKEND_SRC CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/platform/web/*.cpp")
else()
  file(GLOB_RECURSE SORTLY_BACKEND_SRC CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/platform/desktop/*.cpp")
endif()

add_library(SortlyPlatform STATIC ${SORTLY_BACKEND_SRC})
add_library(Sortly::Platform ALIAS SortlyPlatform)

target_link_libraries(SortlyPlatform
  PUBLIC
    Sortly::Core
  PRIVATE
    $<$<NOT:$<BOOL:${EMSCRIPTEN}>>:glfw::glfw>
    $<$<PLATFORM_ID:Windows>:ntdll>
)

# ------------------------------------------------------------------------------
#  3. Executable
# ------------------------------------------------------------------------------
add_executable(SortlyGui src/main.cpp)

target_link_libraries(SortlyGui PRIVATE Sortly::Platform)

target_link_options(SortlyGui PRIVATE
  $<$<AND:$<PLATFORM_ID:Windows>,$<NOT:$<CONFIG:Debug>>,$<CXX_COMPILER_ID:MSVC>>:/ENTRY:mainCRTStartup>
  $<$<AND:$<PLATFORM_ID:Windows>,$<NOT:$<CONFIG:Debug>>,$<CXX_COMPILER_ID:GNU,Clang>>:-Wl,-e,mainCRTStartup>
)

set_target_properties(SortlyGui PROPERTIES
  OUTPUT_NAME      "Sortly"
  WIN32_EXECUTABLE $<NOT:$<CONFIG:Debug>>
)

# Sync runtime assets (fonts, themes, licenses) next to the executable.
add_custom_command(TARGET SortlyGui POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
          "${SORTLY_BASE_FOLDER}/assets"
          "$<TARGET_FILE_DIR:SortlyGui>/assets"
  COMMENT "Syncing Sortly runtime assets..."
)

# ------------------------------------------------------------------------------
#  Common Target Policies
# ------------------------------------------------------------------------------
foreach(_target IN ITEMS SortlyCore SortlyPlatform SortlyGui)
  sortly_configure_platform(${_target})
  sortly_configure_compiler(${_target})
  sortly_configure_warnings(${_target})
  sortly_strip_dead_code(${_target})
  set_target_properties(${_target} PROPERTIES FOLDER "Sortly/Apps")
endforeach()
