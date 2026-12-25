cmake_minimum_required(VERSION 4.5)

include(../../cmake/prelude.cmake)

project(fmt_module_examples LANGUAGES CXX)

if(PROJECT_IS_TOP_LEVEL)
    enable_testing()

    # Find the fmt package containing the function to build the module
    find_package(
        fmt
        12.2.2.1
        EXACT
        REQUIRED
        HINTS "${CMAKE_CURRENT_LIST_DIR}/../../stagedir"
    )
endif()

if(NOT CMAKE_CXX_STANDARD)
    set(CMAKE_CXX_STANDARD 23)
endif()

set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_CXX_STDLIB_MODULES_JSON)
    message(FATAL_ERROR "Missing toolchain support for 'import std;'!")
endif()

set(ALL_TESTS module-test.cc)
message(STATUS "Module tests to be built: ${ALL_TESTS}")

foreach(_file ${ALL_TESTS})
    cmake_path(REMOVE_EXTENSION _file)
    add_executable(${_file})
    target_sources(${_file} PRIVATE ${_file}.cc)

    if(TARGET fmt::fmt-module)
        target_link_libraries(${_file} fmt::fmt-module)
    else()
        message(FATAL_ERROR "Missing or disabled FMT_MODULE!")
        return()
    endif()

    add_test(NAME ${_file} COMMAND ${_file})
endforeach()
