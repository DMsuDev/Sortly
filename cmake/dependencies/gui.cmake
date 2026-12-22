# ==============================================================================
#  SORTLY - GUI DEPENDENCIES
# ==============================================================================
#  Description: Third-party libraries required by graphical frontends
#               (apps/desktop & apps/web): OpenGL/WebGL, GLFW, Dear ImGui, ImPlot.
#
#  Copyright (c) 2026 @DMsuDev. Licensed under the MIT License.
#  See LICENSE file in the project root for full license text.
# ==============================================================================

include_guard()

block(SCOPE_FOR VARIABLES POLICIES)
  set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
  set(BUILD_SHARED_LIBS OFF)

  # ----------------------------------------------------------------------------
  #  OpenGL & GLFW (Desktop vs Emscripten built-in ports)
  # ----------------------------------------------------------------------------
  if(SORTLY_ENABLE_EMSCRIPTEN)
    add_library(SortlyWebPlatform INTERFACE)
    target_link_options(SortlyWebPlatform INTERFACE
      "-sUSE_GLFW=3"
      "-sUSE_WEBGL2=1"
      "-sMIN_WEBGL_VERSION=2"
      "-sMAX_WEBGL_VERSION=2"
    )
    add_library(glfw::glfw ALIAS SortlyWebPlatform)
  else()
    find_package(OpenGL REQUIRED)

    set(GLFW_BUILD_DOCS     OFF)
    set(GLFW_BUILD_TESTS    OFF)
    set(GLFW_BUILD_EXAMPLES OFF)
    set(GLFW_INSTALL        OFF)

    add_subdirectory("${SORTLY_THIRD_PARTY_DIR}/glfw" "${PROJECT_BINARY_DIR}/third_party/glfw" SYSTEM EXCLUDE_FROM_ALL)
    sortly_disable_third_party_warnings(glfw)
    add_library(glfw::glfw ALIAS glfw)
  endif()

  # ----------------------------------------------------------------------------
  #  Dear ImGui + GLFW / OpenGL3 backends
  #  third_party/imgui holds the official "docking" tag (v1.91.9b-docking):
  #  only that variant can move windows outside the main one (multi-viewports).
  #  Keep the -docking tag when updating.
  # ----------------------------------------------------------------------------
  add_library(SortlyImGui STATIC
    "${SORTLY_THIRD_PARTY_DIR}/imgui/imgui.cpp"
    "${SORTLY_THIRD_PARTY_DIR}/imgui/imgui_draw.cpp"
    "${SORTLY_THIRD_PARTY_DIR}/imgui/imgui_tables.cpp"
    "${SORTLY_THIRD_PARTY_DIR}/imgui/imgui_widgets.cpp"
    "${SORTLY_THIRD_PARTY_DIR}/imgui/backends/imgui_impl_glfw.cpp"
    "${SORTLY_THIRD_PARTY_DIR}/imgui/backends/imgui_impl_opengl3.cpp"
  )
  add_library(Sortly::ImGui ALIAS SortlyImGui)

  target_include_directories(SortlyImGui SYSTEM PUBLIC
    "${SORTLY_THIRD_PARTY_DIR}/imgui"
    "${SORTLY_THIRD_PARTY_DIR}/imgui/backends"
  )
  target_link_libraries(SortlyImGui PUBLIC
    glfw::glfw
    $<$<NOT:$<BOOL:${SORTLY_ENABLE_EMSCRIPTEN}>>:OpenGL::GL>
  )
  set_target_properties(SortlyImGui PROPERTIES FOLDER "third_party")
  sortly_disable_third_party_warnings(SortlyImGui)

  # ----------------------------------------------------------------------------
  #  ImPlot
  # ----------------------------------------------------------------------------
  add_library(SortlyImPlot STATIC
    "${SORTLY_THIRD_PARTY_DIR}/implot/implot.cpp"
    "${SORTLY_THIRD_PARTY_DIR}/implot/implot_items.cpp"
  )
  add_library(Sortly::ImPlot ALIAS SortlyImPlot)

  target_include_directories(SortlyImPlot SYSTEM PUBLIC
    "${SORTLY_THIRD_PARTY_DIR}/implot"
  )
  target_link_libraries(SortlyImPlot PUBLIC Sortly::ImGui)
  set_target_properties(SortlyImPlot PROPERTIES FOLDER "third_party")
  sortly_disable_third_party_warnings(SortlyImPlot)

  # ----------------------------------------------------------------------------
  #  stb_image (isolated translation unit so strict warnings don't touch it)
  # ----------------------------------------------------------------------------
  set(_stb_impl "${CMAKE_CURRENT_BINARY_DIR}/generated/stb_image_impl.cpp")
  file(WRITE "${_stb_impl}"
    "#define STB_IMAGE_IMPLEMENTATION\n"
    "#include <stb_image.h>\n"
  )

  add_library(SortlyStbImage STATIC "${_stb_impl}")
  add_library(Sortly::StbImage ALIAS SortlyStbImage)

  target_include_directories(SortlyStbImage SYSTEM PUBLIC
    "${SORTLY_THIRD_PARTY_DIR}/stb"
  )
  set_target_properties(SortlyStbImage PROPERTIES FOLDER "third_party")
  sortly_disable_third_party_warnings(SortlyStbImage)

endblock()
