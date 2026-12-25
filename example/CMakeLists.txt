# MRE: GCC 16 exposes a constexpr variable as a TU-local entity
# within an extern "C++" linkage specification in a named module.
#
# Usage:
#   CXX=g++-16 cmake -S . -G Ninja -B build --fresh
#   cmake --build build --verbose
#   ctest --test-dir build --output-on-failure
#
# Options:
#   -D USE_GLOBAL_MODULE=ON|OFF
#   -D USE_INLINE_VARIABLE=ON|OFF
#   -D USE_FUNCTION_TEMPLATE=ON|OFF

cmake_minimum_required(VERSION 4.5)

include(../cmake/prelude.cmake)

##################################################
project(tu_local_example LANGUAGES CXX)
##################################################

if(NOT CMAKE_CXX_STANDARD)
    set(CMAKE_CXX_STANDARD 23)
endif()

set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(
    USE_GLOBAL_MODULE
    "Attach declarations to the global module using extern C++"
    ON
)

option(USE_INLINE_VARIABLE "Declare the constexpr variable as inline" ON)

option(
    USE_FUNCTION_TEMPLATE
    "Use an exported function template instead of a function"
    ON
)

message(STATUS "CMAKE_CXX_STANDARD=${CMAKE_CXX_STANDARD}")
message(STATUS "USE_GLOBAL_MODULE=${USE_GLOBAL_MODULE}")
message(STATUS "USE_INLINE_VARIABLE=${USE_INLINE_VARIABLE}")
message(STATUS "USE_FUNCTION_TEMPLATE=${USE_FUNCTION_TEMPLATE}")

# Configure the linkage specification.
if(USE_GLOBAL_MODULE)
    set(GLOBAL_MODULE_BEGIN "extern \"C++\" {")
    set(GLOBAL_MODULE_END "}")
else()
    set(GLOBAL_MODULE_BEGIN "")
    set(GLOBAL_MODULE_END "")
endif()

# Configure the linkage of the constexpr variable.
if(USE_INLINE_VARIABLE)
    set(INLINE_VARIABLE "inline ")
else()
    set(INLINE_VARIABLE "")
endif()

# Configure the exported function or function template.
if(USE_FUNCTION_TEMPLATE)
    set(FUNCTION_TEMPLATE "export template <typename T>")
    set(VALUE_TYPE "T")
else()
    set(FUNCTION_TEMPLATE "export")
    set(VALUE_TYPE "int")
endif()

# Generate the module interface.
set(MODULE_SOURCE
    [=[
export module example;

@GLOBAL_MODULE_BEGIN@

namespace detail {

@INLINE_VARIABLE@constexpr bool is_big_endian = false;

}  // namespace detail

@FUNCTION_TEMPLATE@
inline constexpr auto convert(@VALUE_TYPE@ value) noexcept -> @VALUE_TYPE@ {
    if (detail::is_big_endian) {
        return -value;
    }
    return value;
}

@GLOBAL_MODULE_END@
]=]
)

string(CONFIGURE "${MODULE_SOURCE}" MODULE_SOURCE @ONLY)

file(
    CONFIGURE
    OUTPUT "${PROJECT_BINARY_DIR}/example.cppm"
    CONTENT "${MODULE_SOURCE}"
    @ONLY
)

# Generate the module consumer.
file(
    CONFIGURE
    OUTPUT "${PROJECT_BINARY_DIR}/main.cpp"
    CONTENT
        [=[
import example;

auto main() -> int {
    static_assert(convert(42) == 42);
    return 0;
}
]=]
    @ONLY
)

# Build the named module.
add_library(example STATIC)

target_sources(
    example
    PUBLIC
        FILE_SET CXX_MODULES
            BASE_DIRS "${PROJECT_BINARY_DIR}"
            FILES "${PROJECT_BINARY_DIR}/example.cppm"
)

# Build the module consumer.
add_executable(example-main "${PROJECT_BINARY_DIR}/main.cpp")
target_link_libraries(example-main PRIVATE example)

enable_testing()

add_test(NAME example-main COMMAND example-main)
