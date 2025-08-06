cmake_minimum_required(VERSION 3.22)

project(implot)
add_library(implot INTERFACE)


set_target_properties(implot PROPERTIES IMPLOT_DIR ${CMAKE_SOURCE_DIR}/implot)
set(IMPLOT_DIR "${CMAKE_SOURCE_DIR}/implot")

if(UNIX)

target_include_directories(implot INTERFACE
    ${IMPLOT_DIR}
)
endif(UNIX)

if(WIN32)
target_include_directories(implot INTERFACE
    /usr/x86_64-w64-mingw32/include/c++/${CMAKE_CXX_COMPILER_VERSION}
    /usr/x86_64-w64-mingw32/include
    ${IMPLOT_DIR}
)
endif(WIN32)


target_sources(implot INTERFACE
    ${IMPLOT_DIR}/implot.cpp
    ${IMPLOT_DIR}/implot_items.cpp
)