cmake_minimum_required(VERSION 3.22)

project(imgui)
add_library(imgui INTERFACE)


set_target_properties(imgui PROPERTIES IMGUI_DIR "${CMAKE_SOURCE_DIR}/imgui")
set(IMGUI_DIR "${CMAKE_SOURCE_DIR}/imgui")

target_include_directories(imgui INTERFACE
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
)

add_compile_definitions(
    IMGUI_USE_WCHAR32
)

target_sources(imgui INTERFACE
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/imgui_demo.cpp
    ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
    ${IMGUI_DIR}/misc/cpp/imgui_stdlib.cpp
)
