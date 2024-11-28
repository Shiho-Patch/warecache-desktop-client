cmake_minimum_required(VERSION 3.22)

project(imgui-filedialog)
add_library(imgui-filedialog INTERFACE)
set_target_properties(imgui-filedialog PROPERTIES FILEDIALOG_DIR ${CMAKE_SOURCE_DIR}/imgui-filedialog/L2DFileDialog)
set(FILEDIALOG_DIR "${CMAKE_SOURCE_DIR}/imgui-filedialog/L2DFileDialog")

target_include_directories(imgui-filedialog INTERFACE
        ${FILEDIALOG_DIR}/src
        ${CMAKE_SOURCE_DIR}/imgui
)

# target_sources(imgui-filedialog INTERFACE
#     $(FILEDIALOG_DIR)/implot.cpp
#     $(FILEDIALOG_DIR)/implot_items.cpp
# )