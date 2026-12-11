# ==============================================================================
#  SORTLY - WEB APPLICATION (WEBASSEMBLY)
# ==============================================================================
#  Description: Emscripten WebAssembly bundle (index.html, .js, .wasm, .data).
#
#  Copyright (c) 2026 @DMsuDev. Licensed under the MIT License.
#  See LICENSE file in the project root for full license text.
# ==============================================================================

if(NOT SORTLY_ENABLE_EMSCRIPTEN)
  message(FATAL_ERROR "[Sortly] apps/web requires SORTLY_ENABLE_EMSCRIPTEN to be ON.")
endif()

# ------------------------------------------------------------------------------
#  Sources & Assets
# ------------------------------------------------------------------------------
file(GLOB_RECURSE SORTLY_WEB_SRC    CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
file(GLOB_RECURSE SORTLY_WEB_PUBLIC CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/public/*")
file(GLOB_RECURSE SORTLY_WEB_FONTS  CONFIGURE_DEPENDS "${SORTLY_BASE_FOLDER}/assets/fonts/*")

set(SORTLY_WEB_SHELL "${CMAKE_CURRENT_SOURCE_DIR}/shell.html")

# ------------------------------------------------------------------------------
#  Web Executable
# ------------------------------------------------------------------------------
add_executable(SortlyWeb ${SORTLY_WEB_SRC})

target_include_directories(SortlyWeb PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")

target_link_libraries(SortlyWeb
  PRIVATE
    Sortly::Core
    glfw::glfw
)

target_link_options(SortlyWeb PRIVATE
  "-sALLOW_MEMORY_GROWTH=1"
  "-Wno-pthreads-mem-growth"
  "-sDISABLE_EXCEPTION_CATCHING=0"
  "--shell-file"   "${SORTLY_WEB_SHELL}"
  "--preload-file" "${SORTLY_BASE_FOLDER}/assets/fonts@/assets/fonts"
)

set_target_properties(SortlyWeb PROPERTIES
  OUTPUT_NAME  "index"
  SUFFIX       ".html"
  FOLDER       "Sortly/Apps"
  LINK_DEPENDS "${SORTLY_WEB_SHELL};${SORTLY_WEB_PUBLIC};${SORTLY_WEB_FONTS}"
)

# Sync web shell static assets (loader.css, loader.js) next to index.html.
add_custom_command(TARGET SortlyWeb POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
          "${CMAKE_CURRENT_SOURCE_DIR}/public"
          "$<TARGET_FILE_DIR:SortlyWeb>"
  COMMENT "Syncing Sortly web shell assets..."
)

# ------------------------------------------------------------------------------
#  Target Policies
# ------------------------------------------------------------------------------
sortly_configure_platform(SortlyWeb)
sortly_configure_compiler(SortlyWeb)
sortly_configure_warnings(SortlyWeb)
sortly_strip_dead_code(SortlyWeb)
