set(CMAKE_C_COMPILER_ID GNU)
set(CMAKE_CXX_COMPILER_ID GNU)
set(CMAKE_SYSTEM_NAME Linux)

set(ENABLED_WARNINGS "-Wall -Wextra -Wdouble-promotion -Wformat -Wnull-dereference \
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


set(CFLAG_OPTIONS "-fstack-protector -fstack-clash-protection -D_FORTIFY_SOURCES=2 -D_GNU_SOURCE -fsanitize=undefined")

set(CMAKE_C_FLAGS "${ENABLED_WARNINGS} ${CFLAG_OPTIONS}")
set(CMAKE_CXX_FLAGS "${ENABLED_WARNINGS} ${CFLAG_OPTIONS}")

set(DEBUG_TRACKING "-fvar-tracking -fvar-tracking-assignments -ginline-points -gstatement-frontiers")

if(CMAKE_BUILD_TYPE MATCHES Debug)
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} ${DEBUG_TRACKING} -Og -ggdb3")
    set(CMAKE_CXX_FLAGS "${CMAKE_C_FLAGS} ${DEBUG_TRACKING} -Og -ggdb3")

endif()

if(CMAKE_BUILD_TYPE MATCHES Release)
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O2")
    set(CMAKE_CXX_FLAGS "${CMAKE_C_FLAGS} -O2")
endif()

