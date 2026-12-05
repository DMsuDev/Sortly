# ==============================================================================
#  SORTLY - DESKTOP APPLICATION
# ==============================================================================
#  Description: Native desktop executable (Windows, Linux, macOS).
#
#  Copyright (c) 2026 @DMsuDev. Licensed under the MIT License.
#  See LICENSE file in the project root for full license text.
# ==============================================================================

file(GLOB_RECURSE SORTLY_DESKTOP_SRC CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

add_executable(SortlyDesktop ${SORTLY_DESKTOP_SRC})

target_link_libraries(SortlyDesktop
  PRIVATE
    Sortly::Core
    glfw::glfw
    $<$<PLATFORM_ID:Windows>:ntdll>
)

target_link_options(SortlyDesktop PRIVATE
  $<$<AND:$<PLATFORM_ID:Windows>,$<NOT:$<CONFIG:Debug>>,$<CXX_COMPILER_ID:MSVC>>:/ENTRY:mainCRTStartup>
  $<$<AND:$<PLATFORM_ID:Windows>,$<NOT:$<CONFIG:Debug>>,$<CXX_COMPILER_ID:GNU,Clang>>:-Wl,-e,mainCRTStartup>
)

set_target_properties(SortlyDesktop PROPERTIES
  OUTPUT_NAME      "Sortly"
  WIN32_EXECUTABLE $<NOT:$<CONFIG:Debug>>
  FOLDER           "Sortly/Apps"
)

# Sync runtime assets (fonts, themes, licenses) next to the executable.
add_custom_command(TARGET SortlyDesktop POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
          "${SORTLY_BASE_FOLDER}/assets"
          "$<TARGET_FILE_DIR:SortlyDesktop>/assets"
  COMMENT "Syncing Sortly runtime assets..."
)

sortly_configure_platform(SortlyDesktop)
sortly_configure_compiler(SortlyDesktop)
sortly_configure_warnings(SortlyDesktop)
sortly_strip_dead_code(SortlyDesktop)
