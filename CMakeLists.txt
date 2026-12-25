# Starting with CMake v4.5 C++23 `import std` supports as stable feature!
cmake_minimum_required(VERSION 4.5)

include(cmake/prelude.cmake)

#==================================================
project(
    fmt
    VERSION 12.2.2.1
    DESCRIPTION "A modern formatting library"
    HOMEPAGE_URL https://fmt.dev/12.2/
    LANGUAGES CXX
)
#==================================================

# ---------------------------------------------------------------------------
# Ensure binaries find the correct libstdc++ at runtime when using a
# non-system GCC (e.g. /opt/gcc-16). Without this, CTest fails because the
# dynamic linker finds the system's older libstdc++ which lacks required
# GLIBCXX symbols.
# ---------------------------------------------------------------------------
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    set(_suffix .so)
    if(APPLE)
        set(_suffix .dylib)
    endif()
    execute_process(
        COMMAND ${CMAKE_CXX_COMPILER} -print-file-name=libstdc++${_suffix}
        OUTPUT_VARIABLE _gcc_stdcxx_path
        OUTPUT_STRIP_TRAILING_WHITESPACE
    )
    if(_gcc_stdcxx_path)
        cmake_path(GET _gcc_stdcxx_path PARENT_PATH _gcc_lib_dir)
        get_filename_component(_gcc_lib_dir "${_gcc_lib_dir}" REALPATH)
        list(APPEND CMAKE_BUILD_RPATH "${_gcc_lib_dir}")
        message(STATUS "GCC libstdc++ rpath: ${_gcc_lib_dir}")
    endif()
endif()
# ---------------------------------------------------------------------------

include(cmake/variables.cmake)

if(NOT CMAKE_CXX_STANDARD)
    set(CMAKE_CXX_STANDARD 23)
    set(CMAKE_CXX_EXTENSIONS OFF)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
endif()

option(FMT_MODULE "Export a CXX_MODULE fmt-module if possible" ON)
option(FMT_IMPORT_STD "Import the module std" ${FMT_MODULE})

if(CMAKE_CXX_SCAN_FOR_MODULES AND CMAKE_CXX_STDLIB_MODULES_JSON)
    list(APPEND CPPdefinitions FMT_MODULE)
    list(APPEND CPPdefinitions FMT_IMPORT_STD)
    list(APPEND CPPdefinitions FMT_ATTACH_TO_GLOBAL_MODULE)
endif()

message(STATUS "CMAKE_CXX_SCAN_FOR_MODULES=${CMAKE_CXX_SCAN_FOR_MODULES}")
message(STATUS "CPPdefinitions=${CPPdefinitions}")

# ---- add dependency libraries ----

include(cmake/CPM.cmake)

# TODO(CK): not yet used!
# cpmaddpackage(
#     NAME googletest
#     GITHUB_REPOSITORY google/googletest
#     GIT_TAG v1.18.0
#     VERSION 1.18.0
# )

cpmaddpackage(
    NAME fmt
    GITHUB_REPOSITORY fmtlib/fmt
    GIT_TAG 427452b47f22ca267dae6604044d1d3ae63ee3d0 # 12.2.0-279-g427452b4
    VERSION 12.2.2.1
    DOWNLOAD_ONLY ON
    PATCH_COMMAND git apply -p 1 ${CMAKE_CURRENT_SOURCE_DIR}/fmt.patch
)

# -----------------------------------------
# ---- Collect the fmt library sources ----
# -----------------------------------------

# TODO(CK): manually  apply the patch if needed (compare) and possible!
if(
    EXISTS ${fmt_SOURCE_DIR}/src/fmt.cc
    AND NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/module/fmt.cppm
)
    configure_file(
        ${fmt_SOURCE_DIR}/src/fmt.cc
        ${CMAKE_CURRENT_SOURCE_DIR}/module/fmt.cppm
        COPYONLY
    )
endif()

configure_file(
    ${fmt_SOURCE_DIR}/src/format.cc
    ${CMAKE_CURRENT_SOURCE_DIR}/module/format.cc
    COPYONLY
)
configure_file(
    ${fmt_SOURCE_DIR}/src/os.cc
    ${CMAKE_CURRENT_SOURCE_DIR}/module/os.cc
    COPYONLY
)

file(
    GLOB_RECURSE _fmt_all_sources
    CONFIGURE_DEPENDS
    RELATIVE ${CMAKE_CURRENT_LIST_DIR}
    module/*.cc
)

# -----------------------------------------
# -----------------------------------------

#
# build the fmt interface library
#
add_library(fmt-header-only INTERFACE)
add_library(fmt::fmt-header-only ALIAS fmt-header-only)

file(
    GLOB_RECURSE _fmt_public_header
    CONFIGURE_DEPENDS
    # NO! RELATIVE ${fmt_SOURCE_DIR}/include
    ${fmt_SOURCE_DIR}/include/fmt/*.h
)
target_sources(
    fmt-header-only
    INTERFACE
        FILE_SET HEADERS
            BASE_DIRS ${fmt_SOURCE_DIR}/include
            FILES ${_fmt_public_header}
)

set_target_properties(
    fmt-header-only
    PROPERTIES VERIFY_INTERFACE_HEADER_SETS ${PROJECT_IS_TOP_LEVEL}
)
target_compile_definitions(fmt-header-only INTERFACE FMT_HEADER_ONLY)
target_compile_features(fmt-header-only INTERFACE cxx_std_17)
set_target_properties(fmt-header-only PROPERTIES CXX_SCAN_FOR_MODULES OFF)

# Unicode support requires compiling with /utf-8.
target_compile_options(
    fmt-header-only
    INTERFACE $<$<AND:$<COMPILE_LANGUAGE:CXX>,$<CXX_COMPILER_ID:MSVC>>:/utf-8>
)

#
# build the fmt library
#
if(FMT_MODULE)
    add_library(fmt-module)
    add_library(fmt::fmt-module ALIAS fmt-module)
    target_compile_options(
        fmt-module
        PUBLIC $<$<AND:$<COMPILE_LANGUAGE:CXX>,$<CXX_COMPILER_ID:MSVC>>:/utf-8>
    )

    if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
        target_compile_features(fmt-module PUBLIC cxx_std_23)
        target_compile_options(fmt-module PUBLIC /std:c++latest)
    else()
        target_compile_features(fmt-module PUBLIC cxx_std_26)
    endif()

    message(STATUS "FMT_MODULE=${FMT_MODULE}")
    target_sources(
        fmt-module
        PUBLIC
            FILE_SET public_modules
                TYPE CXX_MODULES
                BASE_DIRS module
                FILES module/fmt.cppm
            FILE_SET HEADERS
                BASE_DIRS ${fmt_SOURCE_DIR}/include
                FILES ${_fmt_public_header}
    )
    target_compile_definitions(fmt-module PRIVATE ${CPPdefinitions})
    set_target_properties(
        fmt-module
        PROPERTIES VERIFY_INTERFACE_HEADER_SETS OFF
    )
    #NO! target_link_libraries(fmt-module PUBLIC fmt-header-only)

    if(FMT_WARNINGS_AS_ERRORS AND FMT_DEVELOPER_MODE AND UNIX)
        target_compile_options(fmt-module PRIVATE -Werror)
    endif()
else()
    add_library(fmt)
    add_library(fmt::fmt ALIAS fmt)
    message(WARNING "Missing or disabled support for FMT_MODULE!")
    target_sources(
        fmt
        PRIVATE ${_fmt_all_sources}
        PUBLIC
            FILE_SET HEADERS
                BASE_DIRS ${fmt_SOURCE_DIR}/include
                FILES ${_fmt_public_header}
    )
    target_compile_options(
        fmt
        PUBLIC $<$<AND:$<COMPILE_LANGUAGE:CXX>,$<CXX_COMPILER_ID:MSVC>>:/utf-8>
    )
endif()

# ---- Install rules ----

if(NOT CMAKE_SKIP_INSTALL_RULES)
    include(cmake/install-rules.cmake)
endif()

# ---- Developer mode ----

if(NOT FMT_DEVELOPER_MODE)
    return()
elseif(NOT PROJECT_IS_TOP_LEVEL)
    message(AUTHOR_WARNING "Developer mode is intended for developers of fmt")
endif()

include(cmake/dev-mode.cmake)
