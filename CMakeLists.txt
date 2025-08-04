cmake_minimum_required(VERSION 3.22)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_EXTENSIONS ON)

set(CMAKE_FIND_LIBRARY_SUFFIXES ".a")
set(BUILD_SHARED_LIBS OFF)
# set(CMAKE_EXE_LINKER_FLAGS "-static")

# set(CMAKE_INCLUDE_CURRENT_DIR ON)

set(CROSS_COMPILE OFF CACHE BOOL "Enable Cross Compilation")
set(CROSS_COMPILE_TGT "Windows" CACHE STRING "Operating System to cross compile to")

# Define the build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug")
endif()

# Set the project name
set(CMAKE_PROJECT_NAME warecache)

# Enable compile command to ease indexing with e.g. clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

# Core project settings
project(${CMAKE_PROJECT_NAME})
message("Build type: " ${CMAKE_BUILD_TYPE})

# Enable CMake support for ASM, C, and C++
enable_language(C ASM CXX)



# Create an executable object type
add_executable(${CMAKE_PROJECT_NAME})

# Add bundled libraries

set(BUILD_STATIC ON)
set(BUILD_SHARED_LIBS OFF)
set(BUILD_BASE64URL OFF)


if (WIN32 OR (CROSS_COMPILE AND (${CROSS_COMPILE_TGT} STREQUAL "Windows")))
	message("Cross compiling for Windows")
    list(APPEND CMAKE_MODULE_PATH "${CMAKE_BINARY_DIR}/libs/install/windows")

    include(ExternalProject)

    ExternalProject_Add(orcania
        GIT_REPOSITORY https://gitlab.slant.tech/open-source/orcania.git
        SOURCE_DIR ${CMAKE_BINARY_DIR}/libs/orcania
        GIT_TAG v2.3.3_cmake
        INSTALL_DIR ${CMAKE_BINARY_DIR}/libs/install/windows
        CMAKE_ARGS -DCMAKE_TOOLCHAIN_FILE=${CMAKE_SOURCE_DIR}/cmake/windows_toolchain.cmake -DIMPORTED_IMPLIB=${CMAKE_BINARY_DIR}/libs/install/windows -DORCANIA_INSTALL_CMAKEDIR=${CMAKE_BINARY_DIR}/libs/install/windows -DCMAKE_INSTALL_PREFIX=${CMAKE_BINARY_DIR}/libs/install/windows -DCMAKE_C_FLAGS="-Wno-error" -DBUILD_STATIC=ON -DBUILD_SHARED=OFF -DBUILD_BASE64URL=off
    )

    ExternalProject_Add(yder
        SOURCE_DIR ${CMAKE_BINARY_DIR}/libs/yder
        GIT_REPOSITORY https://gitlab.slant.tech/open-source/yder.git
        GIT_TAG v1.4.20_cmake
        INSTALL_DIR ${CMAKE_BINARY_DIR}/libs/install/windows
        CMAKE_ARGS -DCMAKE_TOOLCHAIN_FILE=${CMAKE_SOURCE_DIR}/cmake/windows_toolchain.cmake -DTARGET_NAME=orcania -DORCANIA_INSTALL_CMAKEDIR=${CMAKE_BINARY_DIR}/libs/install/windows -DIMPORTED_IMPLIB=${CMAKE_BINARY_DIR}/libs/install/windows -DCMAKE_INSTALL_PREFIX=${CMAKE_BINARY_DIR}/libs/install/windows -DCMAKE_C_FLAGS="-Wno-error" -DBUILD_STATIC=ON -DBUILD_SHARED=OFF-DBUILD_BASE64URL=off
        DEPENDS orcania
        BUILD_COMMAND ${MAKE_EXE} install
    )
    set( ORCANIA_INC orcania ${CMAKE_BINARY_DIR}/libs/install/windows/include)
    set( YDER_INC yder ${CMAKE_BINARY_DIR}/libs/install/windows/include)

    # find_package(orcania REQUIRED)
    # find_package(yder REQUIRED)
endif(WIN32 OR (CROSS_COMPILE AND (${CROSS_COMPILE_TGT} STREQUAL "Windows")))


if( CROSS_COMPILE )
	message("Cross compiling enabled")
	if( ${CROSS_COMPILE_TGT} STREQUAL "Windows" )
		message("Cross compiling for Windows")
		include(cmake/gcc-windows.cmake)
	endif( ${CROSS_COMPILE_TGT} STREQUAL "Windows" )
else()
	if (WIN32)
	    include(cmake/gcc-windows.cmake)
	endif(WIN32)
	if(UNIX)
	    include(cmake/gcc-linux.cmake)
	endif(UNIX)
endif( CROSS_COMPILE )

# Add rust library
add_subdirectory(wc-api)


# Add additional packages
find_package(glfw3 REQUIRED)
find_package(OpenGL REQUIRED)
find_package(OpenSSL REQUIRED)
# find_package(Yder REQUIRED)
# find_package(Orcania REQUIRED)


add_subdirectory(cmake/imgui)
add_subdirectory(cmake/implot)
add_subdirectory(cmake/imgui-filedialog)

# find_package(orcania REQUIRED)
# find_package(yder REQUIRED)


target_link_libraries(
    glfw
    INTERFACE
        GL
        pthread
        imgui
        implot
        imgui-filedialog
        yder
        orcania
        ssl
        crypto

)




#Add linking steps
get_target_property(WCAPI_DIR wcapi WCAPI_DIR)
get_target_property(IMGUI_DIR imgui IMGUI_DIR)
get_target_property(FILEDIALOG_DIR imgui-filedialog FILEDIALOG_DIR)
get_target_property(IMPLOT_DIR implot IMPLOT_DIR)
add_dependencies(${CMAKE_PROJECT_NAME} wcapi)
add_dependencies(${CMAKE_PROJECT_NAME} imgui)
add_dependencies(${CMAKE_PROJECT_NAME} implot)
add_dependencies(${CMAKE_PROJECT_NAME} imgui-filedialog)

# Setup include files
# get_target_property( WCAPI_INC wcapi INTERFACE_INCLUDE_DIRECTORIES)
get_target_property( IMGUI_INC imgui INTERFACE_INCLUDE_DIRECTORIES)
get_target_property( IMPLOT_INC implot INTERFACE_INCLUDE_DIRECTORIES)
get_target_property( FILEDIALOG_INC imgui-filedialog INTERFACE_INCLUDE_DIRECTORIES)
if(WIN32)
include_directories(${CMAKE_PROJECT_NAME}
    ${PROJECT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_BINARY_DIR}
    ${IMGUI_INC}
    ${IMPLOT_INC}
    ${FILEDIALOG_INC}
    ${ORCANIA_INC}
    ${YDER_INC}
)
target_link_directories(${CMAKE_PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_BINARY_DIR}/libs/install/windows/libs
)

target_link_libraries(${CMAKE_PROJECT_NAME}
    glfw
    imgui
    implot
    imgui-filedialog
    ${CMAKE_CURRENT_BINARY_DIR}/wc-api/libwc_api.a
    liborcania.a
    libyder.a
)
endif(WIN32)

if(UNIX)

include_directories(${CMAKE_PROJECT_NAME}
    ${PROJECT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_BINARY_DIR}
    ${IMGUI_INC}
    ${IMPLOT_INC}
    ${FILEDIALOG_INC}

)


target_link_libraries(${CMAKE_PROJECT_NAME}
    glfw
    imgui
    implot
    imgui-filedialog
    ${CMAKE_CURRENT_BINARY_DIR}/wc-api/libwc_api.a
)
endif(UNIX)



# Setup source files
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    src/main.cpp
    src/utils.cpp
    src/ui/ui_main.cpp
    src/ui/ui_boms.cpp
    src/ui/ui_menu_bar.cpp
    src/ui/ui_parts.cpp
    src/ui/ui_part_view.cpp
    src/ui/ui_prj_view.cpp
    src/ui/ui_prjs.cpp
    src/ui/ui_inv_view.cpp
    src/ui/ui_inv_sensor.cpp
    src/ui/ui_import.cpp
    src/ui/ui_utils.cpp
    src/ui/ui_settings.cpp
)


# target_link_directories(${CMAKE_PROJECT_NAME} PRIVATE
#     ${CMAKE_CURRENT_BINARY_DIR}
#     ${CMAKE_CURRENT_BINARY_DIR}/wc-api
# )
