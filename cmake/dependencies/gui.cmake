# ==============================================================================
#  SORTLY - GUI DEPENDENCIES
# ==============================================================================
#  Description: Third-party libraries required only by the graphical frontend
#               (apps/gui): OpenGL, GLFW, Dear ImGui and ImPlot.
#
#  Copyright (c) 2026 @DMsuDev. Licensed under the MIT License.
#  See LICENSE file in the project root for full license text.
# ==============================================================================

include_guard()

block(SCOPE_FOR VARIABLES POLICIES)
  set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
  set(BUILD_SHARED_LIBS OFF)

  # ----------------------------------------------------------------------------
  #  OpenGL
  # ----------------------------------------------------------------------------
  find_package(OpenGL REQUIRED)

  # ----------------------------------------------------------------------------
  #  GLFW
  # ----------------------------------------------------------------------------
  set(GLFW_BUILD_DOCS     OFF)
  set(GLFW_BUILD_TESTS    OFF)
  set(GLFW_BUILD_EXAMPLES OFF)
  set(GLFW_INSTALL        OFF)

  add_subdirectory("${SORTLY_THIRD_PARTY_DIR}/glfw" "${PROJECT_BINARY_DIR}/third_party/glfw" SYSTEM EXCLUDE_FROM_ALL)
  sortly_disable_third_party_warnings(glfw)
  add_library(glfw::glfw ALIAS glfw)

  # ----------------------------------------------------------------------------
  #  Dear ImGui + GLFW / OpenGL3 backends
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
  target_link_libraries(SortlyImGui PUBLIC glfw::glfw OpenGL::GL)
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

endblock()
