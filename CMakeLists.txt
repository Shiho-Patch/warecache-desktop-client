cmake_minimum_required(VERSION 3.22)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_EXTENSIONS ON)
set(CMAKE_CXX_STANDARD_REQUIRED ON)


set(CMAKE_FIND_LIBRARY_SUFFIXES ".a")
set(BUILD_SHARED_LIBS OFF)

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

list(APPEND CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake")

# if (WIN32)
# 	message("Cross compiling for Windows")
#     list(APPEND CMAKE_MODULE_PATH "${CMAKE_BINARY_DIR}/libs/install/windows")

#     include(ExternalProject)

#     ExternalProject_Add(orcania
#         SOURCE_DIR ${CMAKE_BINARY_DIR}/libs/orcania
#         GIT_REPOSITORY https://gitlab.slant.tech/open-source/orcania.git
#         GIT_TAG 2.3.3_cmake
#         INSTALL_DIR ${CMAKE_BINARY_DIR}/libs/install/windows
#         INSTALL_COMMAND make install
#         CMAKE_ARGS -DCMAKE_TOOLCHAIN_FILE=${CMAKE_SOURCE_DIR}/cmake/windows_toolchain.cmake -DORCANIA_INSTALL_CMAKEDIR=${CMAKE_BINARY_DIR}/libs/install/windows -DCMAKE_INSTALL_PREFIX=${CMAKE_BINARY_DIR}/libs/install/windows -DCMAKE_C_FLAGS="-Wno-error" -DBUILD_STATIC=ON -DBUILD_SHARED=OFF -DBUILD_BASE64URL=off
#     )

#     set_target_properties(orcania PROPERTIES IMPORTED_LOCATION "${CMAKE_BINARY_DIR}/libs/install/windows/lib")
#     # set_target_properties(orcania PROPERTIES IMPORTED_IMPLIB "${CMAKE_BINARY_DIR}/libs/install/windows/lib/liborcania.a")

#     ExternalProject_Add(yder
#         SOURCE_DIR ${CMAKE_BINARY_DIR}/libs/yder
#         GIT_REPOSITORY https://gitlab.slant.tech/open-source/yder.git
#         GIT_TAG 1.4.20_cmake
#         INSTALL_DIR ${CMAKE_BINARY_DIR}/libs/install/windows
#         INSTALL_COMMAND make install
#         CMAKE_ARGS -DCMAKE_TOOLCHAIN_FILE=${CMAKE_SOURCE_DIR}/cmake/windows_toolchain.cmake -DTARGET_NAME=orcania -DORCANIA_INSTALL_CMAKEDIR=${CMAKE_BINARY_DIR}/libs/install/windows-DIMPORTED_IMPLIB=${CMAKE_BINARY_DIR}/libs/install/windows/lib/liborcania.a  -DCMAKE_INSTALL_PREFIX=${CMAKE_BINARY_DIR}/libs/install/windows -DCMAKE_C_FLAGS="-Wno-error" -DBUILD_STATIC=ON -DBUILD_SHARED=OFF-DBUILD_BASE64URL=off
#         DEPENDS orcania
#         BUILD_COMMAND ${MAKE_EXE} install
#     )

#     set_target_properties(yder PROPERTIES IMPORTED_LOCATION "${CMAKE_BINARY_DIR}/libs/install/windows/lib")

#     # set_target_properties(yder PROPERTIES IMPORTED_IMPLIB "${CMAKE_BINARY_DIR}/libs/install/windows/lib/yder.a")


#     set( ORCANIA_INC orcania ${CMAKE_BINARY_DIR}/libs/install/windows/include)
#     set( YDER_INC yder ${CMAKE_BINARY_DIR}/libs/install/windows/include)

#     # find_package(orcania REQUIRED)
#     # find_package(yder REQUIRED)
# endif(WIN32)

if( CROSS_COMPILE )
	# message("Cross compiling enabled")
	# if( ${CROSS_COMPILE_TGT} STREQUAL "Windows" )
	# 	message("Cross compiling for Windows cmake include")
	# 	set(CMAKE_TOOLCHAIN_FILE cmake/gcc-windows.cmake)
	# endif( ${CROSS_COMPILE_TGT} STREQUAL "Windows" )
else()
	if(APPLE)
	    include(${CMAKE_SOURCE_DIR}/cmake/clang-macos.cmake)
	elseif(UNIX)
        find_package(GTK REQUIRED)
        if(GTK_FOUND)
            add_library(GTK::GTK INTERFACE IMPORTED)
            set_target_properties(
                GTK::GTK
                PROPERTIES
                    INTERTFACE_INCLUDE_DIRECTORIES "${GTK_INCLUDE_DIR}"
                    INTERFACE_LINK_LIBRARIES "${GTK_LIBRARIES}"
            )
        endif(GTK_FOUND)

	    include(${CMAKE_SOURCE_DIR}/cmake/gcc-linux.cmake)
	endif()
endif( CROSS_COMPILE )

# Add rust library
add_subdirectory(wc-api)

if(WIN32 OR APPLE)

set( SAVE_C_FLAGS ${CMAKE_C_FLAGS})
set( SAVE_CXX_FLAGS ${CMAKE_CXX_FLAGS})

if(APPLE)
    set(CMAKE_C_FLAGS "-fstack-protector -D_FORTIFY_SOURCES=2")
    set(CMAKE_CXX_FLAGS "-std=gnu++17 -DIMGUI_USE_WCHAR32 -fstack-protector -D_FORTIFY_SOURCES=2")
    # macOS has no systemd — disable journald support in yder (matches old Makefile behavior)
    set(WITH_JOURNALD OFF CACHE BOOL "Disable journald on macOS" FORCE)
else()
    set(CMAKE_C_FLAGS "-fstack-protector -fstack-clash-protection -D_FORTIFY_SOURCES=2 -D_GNU_SOURCE")
    set(CMAKE_CXX_FLAGS "-std=gnu++17 -DIMGUI_USE_WCHAR32 -fstack-protector -fstack-clash-protection -D_FORTIFY_SOURCES=2 -D_GNU_SOURCE -fsanitize=undefined")
endif()

add_subdirectory(libs/orcania)
if(APPLE)
    # Point yder's find_package(Orcania) at the build dir config, and stub OrcaniaTargets.cmake
    # which is only generated at install time (the ALIAS targets are already in scope).
    set(Orcania_DIR "${CMAKE_CURRENT_BINARY_DIR}/libs/orcania" CACHE PATH "" FORCE)
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/libs/orcania/OrcaniaTargets.cmake" "")
endif()
add_subdirectory(libs/yder)


set(CMAKE_C_FLAGS ${SAVE_C_FLAGS})
set(CMAKE_CXX_FLAGS ${SAVE_CXX_FLAGS})

set(BUILD_TOMLPP ON CACHE BOOL "Build static TOML Plus Plus library")

else()
set(BUILD_TOMLPP OFF CACHE BOOL "Build static TOML Plus Plus library")
endif()


# Add additional packages
if(APPLE)
    list(APPEND CMAKE_PREFIX_PATH "/opt/homebrew" "/usr/local" "/opt/local")
endif()

find_package(glfw3 REQUIRED)
find_package(OpenGL REQUIRED)
find_package(OpenSSL REQUIRED)
# find_package(Yder REQUIRED)
# find_package(Orcania REQUIRED)


add_subdirectory(cmake/imgui)
# add_subdirectory(cmake/imgui-filedialog)
set(IMCHART_BUILD_DEMO OFF CACHE BOOL "Don't build ImChart standalone demo")
add_subdirectory(imchart)
add_subdirectory(libs/nativefiledialog-extended)

# find_package(orcania REQUIRED)
# find_package(yder REQUIRED)

if(APPLE)
target_link_libraries(
    glfw
    INTERFACE
        imgui
        nfd
        yder
        orcania
        OpenSSL::SSL
        OpenSSL::Crypto
        "-framework OpenGL"
        "-framework Cocoa"
        "-framework IOKit"
        "-framework CoreVideo"
        "-framework Security"
        "-framework SystemConfiguration"
)
elseif(UNIX)
target_link_libraries(
    glfw
    INTERFACE
        GL
        pthread
        imgui
        # imgui-filedialog
        nfd
        yder
        orcania
        ssl
        crypto

)
endif()

if(WIN32)
target_link_libraries(
    glfw
    INTERFACE
        pthread
        imgui
        # imgui-filedialog
        uuid
        ole32
        shell32
        nfd
        yder
        orcania
        ssl
        crypto

)
endif(WIN32)



#Add linking steps
get_target_property(WCAPI_DIR wcapi WCAPI_DIR)
get_target_property(IMGUI_DIR imgui IMGUI_DIR)
# get_target_property(FILEDIALOG_DIR imgui-filedialog FILEDIALOG_DIR)
# get_target_property(NFD_DIR nfd NDF_DIR)
add_dependencies(${CMAKE_PROJECT_NAME} wcapi)
add_dependencies(${CMAKE_PROJECT_NAME} imgui)
add_dependencies(${CMAKE_PROJECT_NAME} nfd)
add_dependencies(${CMAKE_PROJECT_NAME} imchart)


if(BUILD_TOMLPP)
    message("Building toml++")
    set( SAVE_C_FLAGS ${CMAKE_C_FLAGS})
    set( SAVE_CXX_FLAGS ${CMAKE_CXX_FLAGS})

    if(APPLE)
        set(CMAKE_C_FLAGS "-fstack-protector -D_FORTIFY_SOURCES=2")
        set(CMAKE_CXX_FLAGS "-std=gnu++17 -DIMGUI_USE_WCHAR32 -fstack-protector -D_FORTIFY_SOURCES=2")
    else()
        set(CMAKE_C_FLAGS "-fstack-protector -fstack-clash-protection -D_FORTIFY_SOURCES=2 -D_GNU_SOURCE")
        set(CMAKE_CXX_FLAGS "-std=gnu++17 -DIMGUI_USE_WCHAR32 -fstack-protector -fstack-clash-protection -D_FORTIFY_SOURCES=2 -D_GNU_SOURCE -fsanitize=undefined")
    endif()
    # set(TOMLPLUSPLUS_BUILD_MODULES OFF)

    # add_subdirectory(libs/tomlplusplus)
    # # add_dependencies(${CMAKE_PROJECT_NAME} tomlplusplus_tomlplusplus)
    # get_target_property( TOMLPP_INC tomlplusplus_tomlplusplus INTERFACE_INCLUDE_DIRECTORIES)

    target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE ${CMAKE_SOURCE_DIR}/libs/tomlplusplus/include )


    set(CMAKE_C_FLAGS ${SAVE_C_FLAGS})
    set(CMAKE_CXX_FLAGS ${SAVE_CXX_FLAGS})

else()
    find_package(tomlplusplus)
    target_link_libraries(${CMAKE_PROJECT_NAME} PUBLIC tomlplusplus)
endif(BUILD_TOMLPP)

if(WIN32 OR APPLE)
add_dependencies(${CMAKE_PROJECT_NAME} orcania)
add_dependencies(${CMAKE_PROJECT_NAME} yder)
endif()

# Setup include files
# get_target_property( WCAPI_INC wcapi INTERFACE_INCLUDE_DIRECTORIES)
get_target_property( IMGUI_INC imgui INTERFACE_INCLUDE_DIRECTORIES)
get_target_property( IMCHART_INC imchart INTERFACE_INCLUDE_DIRECTORIES)

# get_target_property( FILEDIALOG_INC imgui-filedialog INTERFACE_INCLUDE_DIRECTORIES)
if(WIN32)
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_BINARY_DIR}/libs/install/windows/
    ${PROJECT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_BINARY_DIR}
    ${IMGUI_INC}
    ${IMPLOT_INC}
    ${IMCHART_INC}
)

set_target_properties(orcania PROPERTIES BUILD_SHARED_LIBS OFF)
set_target_properties(yder PROPERTIES BUILD_SHARED_LIBS OFF)


target_link_directories(${CMAKE_PROJECT_NAME} PUBLIC
    ${CMAKE_CURRENT_BINARY_DIR}
    ${CMAKE_CURRENT_BINARY_DIR}/libs/orcania
    ${CMAKE_CURRENT_BINARY_DIR}/libs/yder
    /usr/${TOOLCHAIN_PREFIX}/lib
)
set(CMAKE_EXE_LINKER_FLAGS "-static")

target_link_libraries(${CMAKE_PROJECT_NAME}
    ${CMAKE_CURRENT_BINARY_DIR}/wc-api/libwc_api.a
    msvcrt
    kernel32
    advapi32
    ntdll
    runtimeobject
    secur32
    userenv
    dbghelp
    opengl32
    ncrypt
    crypt32
    crypto
    ssl
    imm32
    gdi32
    glfw
    imgui
    nfd
    imchart
    # imgui-filedialog
    yder_static
    orcania_static
    # ${CMAKE_CURRENT_BINARY_DIR}/libs/orcania/liborcania.dll.a
    # ${CMAKE_CURRENT_BINARY_DIR}/libs/yder/libyder.dll.a
    ws2_32
)
endif(WIN32)

if(APPLE)

include_directories(${CMAKE_PROJECT_NAME}
    ${PROJECT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_BINARY_DIR}
    ${IMGUI_INC}
    ${IMCHART_INC}
    ${TOMLPP_INC}
)

target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE
    glfw
    imgui
    imchart
    nfd
    ${CMAKE_CURRENT_BINARY_DIR}/wc-api/libwc_api.a
)

elseif(UNIX)

include_directories(${CMAKE_PROJECT_NAME}
    ${PROJECT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_BINARY_DIR}
    ${IMGUI_INC}
    ${IMPLOT_INC}
    ${IMCHART_INC}
    ${TOMLPP_INC}
)


target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE
    glfw
    imgui
    imchart
    nfd
    ${CMAKE_CURRENT_BINARY_DIR}/wc-api/libwc_api.a
)
endif()

# Setup source files
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    src/main.cpp
    src/utils.cpp
    src/ui/ui_main.cpp
    src/ui/ui_boms.cpp
    src/ui/ui_menu_bar.cpp
    src/ui/ui_parts.cpp
    src/ui/ui_part_view.cpp
    src/ui/ui_dist_view.cpp
    src/ui/ui_orders_view.cpp
    src/ui/ui_prj_view.cpp
    src/ui/ui_prjs.cpp
    src/ui/ui_inv_view.cpp
    src/ui/ui_inv_sensor.cpp
    src/ui/ui_import.cpp
    src/ui/ui_utils.cpp
    src/ui/ui_users.cpp
    src/ui/ui_dashboard.cpp
    src/ui/ui_settings.cpp
    src/ui/ui_login.cpp
    src/settings/settings.cpp
)




# target_link_directories(${CMAKE_PROJECT_NAME} PRIVATE
#     ${CMAKE_CURRENT_BINARY_DIR}
#     ${CMAKE_CURRENT_BINARY_DIR}/wc-api
# )
