cmake_minimum_required(VERSION 3.22)

project(implot)
add_library(implot INTERFACE)


set_target_properties(implot PROPERTIES IMPLOT_DIR ${CMAKE_SOURCE_DIR}/implot)
set(IMPLOT_DIR "${CMAKE_SOURCE_DIR}/implot")


target_include_directories(implot INTERFACE
    ${IMPLOT_DIR}
)

target_sources(implot INTERFACE
    ${IMPLOT_DIR}/implot.cpp
    ${IMPLOT_DIR}/implot_items.cpp
)