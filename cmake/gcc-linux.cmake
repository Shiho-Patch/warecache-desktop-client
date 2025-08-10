set(CMAKE_C_COMPILER_ID GNU)
set(CMAKE_CXX_COMPILER_ID GNU)
set(CMAKE_SYSTEM_NAME Linux)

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

# set(SANITIZER_OPTIONS "-fsanitize=address -fsanitize=leak")

set(CFLAG_OPTIONS "-fstack-protector -fstack-clash-protection ${SANITIZER_OPTIONS} -D_FORTIFY_SOURCES=2 -D_GNU_SOURCE")
set(CXXFLAG_OPTIONS "-std=gnu++17 -DIMPLOT_NO_FORCE_INLINE -DIMGUI_USE_WCHAR32 -fstack-protector -fstack-clash-protection -D_FORTIFY_SOURCES=2 -D_GNU_SOURCE ${SANITIZER_OPTIONS}")

set(CMAKE_C_FLAGS "${C_ENABLED_WARNINGS} ${CFLAG_OPTIONS}")
set(CMAKE_CXX_FLAGS "${CXX_ENABLED_WARNINGS} ${CXXFLAG_OPTIONS}")

set(DEBUG_TRACKING "-fvar-tracking -fvar-tracking-assignments -ginline-points -gstatement-frontiers")

if(CMAKE_BUILD_TYPE MATCHES Debug)
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} ${DEBUG_TRACKING} -Og -ggdb3" CACHE STRING "C Flags")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${DEBUG_TRACKING} -Og -ggdb3" CACHE STRING "CPP Flags")

endif()

if(CMAKE_BUILD_TYPE MATCHES Release)
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O2" CACHE STRING "C Flags")
    set(CMAKE_CXX_FLAGS "${CMAKE_C_FLAGS} -O2" CACHE STRING "C Flags")
endif()

# set_property(TARGET ${CMAKE_PROJECT_NAME} APPEND PROPERTY LINK_OPTIONS "-libasan")
# target_link_libraries(${CMAKE_PROJECT_NAME} asan)