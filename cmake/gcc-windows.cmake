set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
list( APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/libs/install/windows/lib/cmake" )

set(CMAKE_C_COMPILER_FORCED TRUE)
set(CMAKE_CXX_COMPILER_FORCED TRUE)
set(CMAKE_C_COMPILER_ID GNU)
set(CMAKE_CXX_COMPILER_ID GNU)

set(CMAKE_EXE_LINKER_FLAGS "-static")


set(CMAKE_EXECUTABLE_SUFFIX_ASM     ".exe")
set(CMAKE_EXECUTABLE_SUFFIX_C       ".exe")
set(CMAKE_EXECUTABLE_SUFFIX_CXX     ".exe")

set(TOOLCHAIN_PREFIX                x86_64-w64-mingw32)

set(CMAKE_C_COMPILER                ${TOOLCHAIN_PREFIX}-gcc)
set(CMAKE_ASM_COMPILER              ${CMAKE_C_COMPILER})
set(CMAKE_RC_COMPILER               ${TOOLCHAIN_PREFIX}-windres)
set(CMAKE_CXX_COMPILER              ${TOOLCHAIN_PREFIX}-g++)
set(CMAKE_LINKER                    ${TOOLCHAIN_PREFIX}-gcc)
set(CMAKE_OBJCOPY                   ${TOOLCHAIN_PREFIX}-objcopy)
set(CMAKE_SIZE                      ${TOOLCHAIN_PREFIX}-size)
set(CMAKE_MAKE_PROGRAM              /usr/bin/make)
set(CMAKE_FIND_ROOT_PATH            /usr/${TOOLCHAIN_PREFIX})
# set(CMAKE_INSTALL_LIBDIR            ${CMAKE_BINARY_DIR}/libs)

set(CMAKE_MAKE_PROGRAM ${TOOLCHAIN_PREFIX}cmake)


# adjust the default behavior of the FIND_XXX() commands:
# search programs in the host environment
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)

# search headers and libraries in the target environment
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)

set(C_ENABLED_WARNINGS "-Wall -Wextra -Wdouble-promotion -Wformat -Wnull-dereference \
-Wmissing-include-dirs -Wswitch-enum -Wsync-nand \
-Wunused -Wuninitialized -Winit-self -Winvalid-memory-model \
-Wmaybe-uninitialized  -Wstrict-aliasing -Wstrict-overflow=4 \
-Wstringop-overflow=2 -Wstringop-truncation \
-Wsuggest-attribute=noreturn -Wsuggest-attribute=const \
-Wsuggest-attribute=malloc -Wsuggest-attribute=format \
-Wmissing-format-attribute -Wduplicated-branches \
-Wduplicated-cond -Wtautological-compare -Wtrampolines -Wfloat-equal \
-Wundef -Wunused-macros -Wcast-align -Wconversion \
-Wsizeof-pointer-div -Wsizeof-pointer-memaccess -Wstrict-prototypes \
-Wmissing-prototypes -Wmissing-declarations \
-Wmissing-field-initializers -Wpacked -Wredundant-decls \
-Winline -Wdisabled-optimization -Wunsuffixed-float-constants")

set(CXX_ENABLED_WARNINGS "-Wall -Wextra -Wdouble-promotion -Wformat -Wnull-dereference \
-Wmissing-include-dirs -Wswitch-enum -Wsync-nand \
-Wunused -Wuninitialized -Winit-self -Winvalid-memory-model \
-Wmaybe-uninitialized  -Wstrict-aliasing -Wstrict-overflow=4 \
-Wstringop-overflow=2 -Wstringop-truncation \
-Wsuggest-attribute=noreturn -Wsuggest-attribute=const \
-Wsuggest-attribute=malloc -Wsuggest-attribute=format \
-Wmissing-format-attribute -Wduplicated-branches \
-Wduplicated-cond -Wtautological-compare -Wtrampolines -Wfloat-equal \
-Wundef -Wunused-macros -Wcast-align -Wconversion \
-Wsizeof-pointer-div -Wsizeof-pointer-memaccess \
-Wmissing-declarations \
-Wmissing-field-initializers -Wpacked -Wredundant-decls \
-Wdisabled-optimization")

set(CFLAG_OPTIONS "-fstack-protector -fstack-clash-protection -D_FORTIFY_SOURCES=2 -D_GNU_SOURCE")
set(CXXFLAG_OPTIONS "-std=gnu++17 -D_GLIBCXX_USE_CXX11_ABI=0 -DIMGUI_USE_WCHAR32 -fstack-protector -fstack-clash-protection -D_FORTIFY_SOURCES=2 -D_GNU_SOURCE")

set(CMAKE_C_FLAGS "${C_ENABLED_WARNINGS} ${CFLAG_OPTIONS}")
set(CMAKE_CXX_FLAGS "${CXX_ENABLED_WARNINGS} ${CXXFLAG_OPTIONS}")

if(CMAKE_BUILD_TYPE MATCHES Debug)
    set(CMAKE_C_FLAGS " ${_CMAKE_C_FLAGS} -Og -ggdb3")
    set(CMAKE_CXX_FLAGS " ${_CMAKE_CXX_FLAGS} -Og -ggdb3")

endif()

if(CMAKE_BUILD_TYPE MATCHES Release)
    set(CMAKE_C_FLAGS "${_CMAKE_C_FLAGS} -O2")
    set(CMAKE_CXX_FLAGS "${_CMAKE_CXX_FLAGS} -O2")
endif()