# ==============================================================================
#  SORTLY - GUI APPLICATION
# ==============================================================================
#  Description: Graphical frontend (Dear ImGui + GLFW + OpenGL).
#
#  Copyright (c) 2026 @DMsuDev. Licensed under the MIT License.
#  See LICENSE file in the project root for full license text.
# ==============================================================================

include("${SORTLY_BASE_FOLDER}/cmake/dependencies/gui.cmake")

file(GLOB_RECURSE SORTLY_GUI_SRC CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
list(REMOVE_ITEM SORTLY_GUI_SRC "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp")

# ------------------------------------------------------------------------------
#  Core GUI Library (all application code except entry point)
# ------------------------------------------------------------------------------
add_library(SortlyGuiLib STATIC ${SORTLY_GUI_SRC})
add_library(Sortly::GuiLib ALIAS SortlyGuiLib)

target_include_directories(SortlyGuiLib PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")

target_compile_definitions(SortlyGuiLib PRIVATE
  SORTLY_VERSION_MAJOR=${PROJECT_VERSION_MAJOR}
  SORTLY_VERSION_MINOR=${PROJECT_VERSION_MINOR}
  SORTLY_VERSION_PATCH=${PROJECT_VERSION_PATCH}
  SORTLY_VERSION_PRERELEASE="${SORTLY_VERSION_PRERELEASE}"
  $<$<CONFIG:Debug>:SORTLY_DEBUG>
)

target_link_libraries(SortlyGuiLib
  PUBLIC
    sortrace::sortrace
    Sortly::ImGui
    Sortly::ImPlot
    vigil::vigil
    Foundry::Foundry
    glfw::glfw
  PRIVATE
    nlohmann_json::nlohmann_json
    $<$<PLATFORM_ID:Windows>:ntdll>
)

# ------------------------------------------------------------------------------
#  Executable
# ------------------------------------------------------------------------------
add_executable(SortlyGui src/main.cpp)

target_link_libraries(SortlyGui PRIVATE Sortly::GuiLib)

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
foreach(_target IN ITEMS SortlyGuiLib SortlyGui)
  sortly_configure_platform(${_target})
  sortly_configure_compiler(${_target})
  sortly_configure_warnings(${_target})
  sortly_strip_dead_code(${_target})
  set_target_properties(${_target} PROPERTIES FOLDER "Sortly/Apps")
endforeach()
