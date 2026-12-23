cmake_minimum_required(VERSION 3.31...4.5)

option(
    CMAKE_CXX_SCAN_FOR_MODULES
    "Whether to scan C++ source files for module dependencies"
    ON
)

include(../cmake/prelude.cmake)

project(fmt_test LANGUAGES CXX)

include(../cmake/folders.cmake OPTIONAL)
include(../cmake/windows-set-path.cmake OPTIONAL)

# ---- Dependencies ----

if(PROJECT_IS_TOP_LEVEL)
    enable_testing()

    # XXX set(CMAKE_CXX_MODULE_STD ON)
    set(CMAKE_CXX_STANDARD 23)
    set(CMAKE_CXX_EXTENSIONS OFF)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)

    find_package(fmt 12.2.2.1 EXACT REQUIRED HINT ../stagedir/lib)
    # TODO(CK): find_package(GTest 1.18.0)
endif()

# -------------------------------------------
# -- OPTIONAL: Collect the fmt test sources --
# -------------------------------------------
set(_tests
    header-only-test.cc
    # XXX module-test.cc
    test-main.cc
    gtest-extra.cc
    gtest-extra.h
)
foreach(_test ${_tests})
    if(
        EXISTS ${fmt_SOURCE_DIR}/test/${_test}
        AND NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${_test}
    )
        configure_file(
            ${fmt_SOURCE_DIR}/test/${_test}
            ${CMAKE_CURRENT_SOURCE_DIR}/${_test}
            COPYONLY
        )
    endif()
    cmake_path(REMOVE_EXTENSION _test)
    if(${_test} STREQUAL gtest-extra OR ${_test} STREQUAL test-main)
        continue()
    endif()
    add_executable(${_test} ${_test}.cc)
endforeach()

# ---- Tests ----

# TODO(CK): not yet!
if(NO AND FMT_USE_MODULES)
    target_sources(module-test PRIVATE test-main.cc)
    target_compile_features(module-test PRIVATE cxx_std_23)
    target_link_libraries(
        module-test
        fmt::fmt-module
        gtest-extra
        GTest::gtest_main
    )
endif()

if(TARGET GTest::gmock AND TARGET GTest::gtest)
    add_library(gtest-extra gtest-extra.cc gtest-extra.h) # FIXME: needs fmt/os.h CK?
    set_target_properties(gtest-extra PROPERTIES CXX_SCAN_FOR_MODULES OFF)
    target_link_libraries(
        gtest-extra
        PUBLIC fmt::fmt-header-only GTest::gmock GTest::gtest
    )
endif()

set_target_properties(header-only-test PROPERTIES CXX_SCAN_FOR_MODULES OFF)
target_link_libraries(header-only-test PRIVATE fmt::fmt-header-only)
# NOTE: origin tests needs more ...
# TODO(CK): target_sources(header-only-test ../os.cc)

if(NOT DEFINED CMAKE_PREFIX_PATH)
    set(CMAKE_PREFIX_PATH ${CMAKE_INSTALL_PREFIX})
endif()

# test if the targets are findable from the install prefix directory
# NOTE: For an INTERFACE library and multi config generators, we may always use
# the -C Release config type instead of $<CONFIG> to prevent problems! CK
# gersemi: off
if(CMAKE_BUILD_TYPE MATCHES "^(Debug|Release)$" AND CMAKE_CXX_SCAN_FOR_MODULES)
    add_test(
        NAME find-package-test
        COMMAND
            ${CMAKE_CTEST_COMMAND} -C $<CONFIG> --build-and-test
            "${CMAKE_CURRENT_SOURCE_DIR}/../module/tests"
            "${CMAKE_CURRENT_BINARY_DIR}/find-package-test"
            --build-generator ${CMAKE_GENERATOR}
            --build-makeprogram ${CMAKE_MAKE_PROGRAM}
            --build-options
            "-D CMAKE_CXX_COMPILER=${CMAKE_CXX_COMPILER}"
            "-D CMAKE_CXX_STANDARD=${CMAKE_CXX_STANDARD}"
            "-D CMAKE_CXX_EXTENSIONS=${CMAKE_CXX_EXTENSIONS}"
            "-D CMAKE_CXX_STANDARD_REQUIRED=${CMAKE_CXX_STANDARD_REQUIRED}"
            "-D CMAKE_BUILD_TYPE=$<CONFIG>"
            "-D CMAKE_PREFIX_PATH=${CMAKE_PREFIX_PATH}"
            "-D CPPdefinitions=${CPPdefinitions}"
            # XXX "-D CMAKE_CXX_MODULE_STD=${CMAKE_CXX_MODULE_STD}"
            "-D CMAKE_CXX_SCAN_FOR_MODULES=${CMAKE_CXX_SCAN_FOR_MODULES}"
            "-D CMAKE_CXX_STDLIB_MODULES_JSON=${CMAKE_CXX_STDLIB_MODULES_JSON}"
            "-D CMAKE_EXPERIMENTAL_CXX_IMPORT_STD=${CMAKE_EXPERIMENTAL_CXX_IMPORT_STD}"
    )
endif()
# gersemi: on

# ---- Setup strict Compiler Warnings ----

# TODO(CK): add_test(NAME module-test COMMAND module-test)
add_test(NAME header-only-test COMMAND header-only-test)

# ---- End-of-file commands ----

if(NOT PROJECT_IS_TOP_LEVEL)
    add_folders(tests)
endif()
