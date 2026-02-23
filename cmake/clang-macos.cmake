set(CMAKE_SYSTEM_NAME Darwin)

set(C_ENABLED_WARNINGS "-Wall -Wextra -Wdouble-promotion -Wformat -Wnull-dereference \
-Wmissing-include-dirs -Wswitch-enum \
-Wunused -Wuninitialized -Winit-self \
-Wstrict-aliasing -Wstrict-overflow=4 \
-Wtautological-compare -Wfloat-equal \
-Wundef -Wunused-macros -Wcast-align -Wconversion \
-Wsizeof-pointer-div -Wsizeof-pointer-memaccess -Wstrict-prototypes \
-Wmissing-prototypes -Wmissing-declarations \
-Wmissing-field-initializers -Wpacked -Wredundant-decls \
-Winline -Wdisabled-optimization")

set(CXX_ENABLED_WARNINGS "-Wall -Wextra -Wdouble-promotion -Wformat -Wnull-dereference \
-Wmissing-include-dirs -Wswitch-enum \
-Wunused -Wuninitialized -Winit-self \
-Wstrict-aliasing -Wstrict-overflow=4 \
-Wtautological-compare -Wfloat-equal \
-Wundef -Wunused-macros -Wcast-align -Wconversion \
-Wsizeof-pointer-div -Wsizeof-pointer-memaccess \
-Wmissing-declarations \
-Wmissing-field-initializers -Wpacked -Wredundant-decls \
-Wdisabled-optimization")

set(CFLAG_OPTIONS "-fstack-protector -D_FORTIFY_SOURCES=2")
set(CXXFLAG_OPTIONS "-std=gnu++17 -DIMPLOT_NO_FORCE_INLINE -DIMGUI_USE_WCHAR32 -fstack-protector -D_FORTIFY_SOURCES=2")

set(CMAKE_C_FLAGS "${C_ENABLED_WARNINGS} ${CFLAG_OPTIONS}")
set(CMAKE_CXX_FLAGS "${CXX_ENABLED_WARNINGS} ${CXXFLAG_OPTIONS}")

if(CMAKE_BUILD_TYPE MATCHES Debug)
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O0 -g" CACHE STRING "C Flags")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O0 -g" CACHE STRING "CPP Flags")
endif()

if(CMAKE_BUILD_TYPE MATCHES Release)
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O2" CACHE STRING "C Flags")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O2" CACHE STRING "CXX Flags")
endif()
