include_guard(GLOBAL)

# ---- In-source guard ----

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_BINARY_DIR)
    message(
        FATAL_ERROR
        "In-source builds are not supported. "
        "Please read the BUILDING document before trying to build this project. "
        "You may need to delete 'CMakeCache.txt' and 'CMakeFiles/' first."
    )
endif()

# -- Use ccache if found --
find_program(CCACHE_EXECUTABLE "ccache" HINTS /usr/local/bin /opt/local/bin)
if(CCACHE_EXECUTABLE)
    message(STATUS "use ccache")
    set(CMAKE_CXX_COMPILER_LAUNCHER
        "${CCACHE_EXECUTABLE}"
        CACHE PATH
        "ccache"
        FORCE
    )
    set(CMAKE_C_COMPILER_LAUNCHER
        "${CCACHE_EXECUTABLE}"
        CACHE PATH
        "ccache"
        FORCE
    )
endif()

option(BUILD_SHARED_LIBS "Build using shared libraries" OFF)

# CMake DEFAULT: set(CMAKE_CXX_SCAN_FOR_MODULES ON)
set(CMAKE_DEBUG_POSTFIX D)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_SKIP_TEST_ALL_DEPENDENCY OFF)
