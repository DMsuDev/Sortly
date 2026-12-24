# ==============================================================================
#  SORTLY - DESKTOP APPLICATION
# ==============================================================================
#  Description: Native desktop executable (Windows, Linux, macOS).
#
#  Copyright (c) 2026 @DMsuDev. Licensed under the MIT License.
#  See LICENSE file in the project root for full license text.
# ==============================================================================

if(SORTLY_ENABLE_EMSCRIPTEN)
  message(FATAL_ERROR "[Sortly] apps/desktop cannot be configured when SORTLY_ENABLE_EMSCRIPTEN is ON.")
endif()

file(GLOB_RECURSE SORTLY_DESKTOP_SRC CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

set(_res_dir "${CMAKE_CURRENT_SOURCE_DIR}/resources")
set(_gen_dir "${CMAKE_CURRENT_BINARY_DIR}/generated")

# ------------------------------------------------------------------------------
#  Embedded Window Icons
# ------------------------------------------------------------------------------
foreach(_size IN ITEMS 64 128 256)
  sortly_embed_binary(
    "${_res_dir}/icons/sortly-icon-${_size}.png"
    kAppIcon${_size}
    "${_gen_dir}/Sortly/AppIcon${_size}.hpp")
endforeach()

# ------------------------------------------------------------------------------
#  Platform Resources
# ------------------------------------------------------------------------------
set(SORTLY_DESKTOP_RES "")
if(WIN32)
  set(SORTLY_ICON_PATH "${_res_dir}/windows/sortly.ico")
  set(SORTLY_DESKTOP_RES "${_gen_dir}/sortly.rc")

  configure_file("${_res_dir}/windows/sortly.rc.in" "${SORTLY_DESKTOP_RES}" @ONLY)
  # Recompile the resource file when only the .ico changes.
  set_source_files_properties("${SORTLY_DESKTOP_RES}" PROPERTIES OBJECT_DEPENDS "${SORTLY_ICON_PATH}")
elseif(APPLE)
  set(SORTLY_DESKTOP_RES "${_res_dir}/macos/sortly.icns")
  set_source_files_properties("${SORTLY_DESKTOP_RES}" PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
endif()

# ------------------------------------------------------------------------------
#  Desktop Executable
# ------------------------------------------------------------------------------
add_executable(SortlyDesktop ${SORTLY_DESKTOP_SRC} ${SORTLY_DESKTOP_RES})

target_include_directories(SortlyDesktop
  PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${_gen_dir}")

# Wayland uses the system's frame either way.
if(SORTLY_NATIVE_FRAME)
  target_compile_definitions(SortlyDesktop PRIVATE SORTLY_NATIVE_FRAME)
endif()

target_link_libraries(SortlyDesktop
  PRIVATE
    Sortly::Ui
    Sortly::StbImage
    glfw::glfw
    $<$<PLATFORM_ID:Windows>:ntdll>
    $<$<PLATFORM_ID:Windows>:comdlg32>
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

if(APPLE)
  set_target_properties(SortlyDesktop PROPERTIES
    MACOSX_BUNDLE                      TRUE
    MACOSX_BUNDLE_BUNDLE_NAME          "Sortly"
    MACOSX_BUNDLE_GUI_IDENTIFIER       "io.github.dmsudev.sortly"
    MACOSX_BUNDLE_BUNDLE_VERSION       "${PROJECT_VERSION}"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
    MACOSX_BUNDLE_ICON_FILE            "sortly.icns"
  )
endif()

# Sync runtime fonts and create an empty user themes directory next to the executable.
add_custom_command(TARGET SortlyDesktop POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
          "${SORTLY_BASE_FOLDER}/assets/fonts"
          "$<TARGET_FILE_DIR:SortlyDesktop>/assets/fonts"
  COMMAND ${CMAKE_COMMAND} -E make_directory
          "$<TARGET_FILE_DIR:SortlyDesktop>/assets/themes"
  COMMENT "Syncing Sortly runtime assets..."
)

# ------------------------------------------------------------------------------
#  Linux Install (desktop entry and icon theme)
# ------------------------------------------------------------------------------
if(UNIX AND NOT APPLE)
  include(GNUInstallDirs)

  install(TARGETS SortlyDesktop RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
  install(DIRECTORY "${SORTLY_BASE_FOLDER}/assets/fonts"
          DESTINATION "${CMAKE_INSTALL_BINDIR}/assets")
  install(FILES "${_res_dir}/linux/sortly.desktop"
          DESTINATION "${CMAKE_INSTALL_DATADIR}/applications")
  install(DIRECTORY "${_res_dir}/linux/icons/"
          DESTINATION "${CMAKE_INSTALL_DATADIR}/icons")
endif()

# ------------------------------------------------------------------------------
#  Target Policies
# ------------------------------------------------------------------------------
sortly_configure_platform(SortlyDesktop)
sortly_configure_compiler(SortlyDesktop)
sortly_configure_warnings(SortlyDesktop)
sortly_strip_dead_code(SortlyDesktop)
