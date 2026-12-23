# fmt-module

Building [fmt](https://github.com/fmtlib/fmt) as a C++ named module and a traditional header-only library from the same source tree using CMake.

The project demonstrates how existing header-based code and modern module-based code can coexist within the same translation unit.

## CMake targets

| Target | Library type | C++ interface |
| --- | --- | --- |
| `fmt::fmt-header-only` | `INTERFACE` | `#include <fmt/format.h>` |
| `fmt::fmt-module` | Compiled library | `import fmt;` |

## Building the header-only target

The header-only target provides the public headers and propagates `FMT_HEADER_ONLY` to its consumers. It does not require a separate compiled fmt library.

```cmake
add_library(fmt-header-only INTERFACE)
add_library(fmt::fmt-header-only ALIAS fmt-header-only)

target_sources(
    fmt-header-only
    INTERFACE
        FILE_SET HEADERS
            BASE_DIRS ${fmt_SOURCE_DIR}/include
            FILES ${_fmt_public_header}
)
target_compile_definitions(fmt-header-only INTERFACE FMT_HEADER_ONLY)
target_compile_features(fmt-header-only INTERFACE cxx_std_17)
set_target_properties(fmt-header-only PROPERTIES CXX_SCAN_FOR_MODULES OFF)
set_target_properties(
    fmt-header-only
    PROPERTIES VERIFY_INTERFACE_HEADER_SETS ${PROJECT_IS_TOP_LEVEL}
)
```

## Building the named module target

The module interface is derived from upstream `src/fmt.cc` and provided as `module/fmt.cppm`. The compiled target exposes both the named module and the public headers through CMake file sets.

```cmake
add_library(fmt-module)
add_library(fmt::fmt-module ALIAS fmt-module)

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
target_compile_definitions(
    fmt-module
    PRIVATE
        FMT_MODULE
        FMT_IMPORT_STD
        FMT_ATTACH_TO_GLOBAL_MODULE
)
```

This example assumes a compiler and standard library supporting `import std`, with CMake standard library module support enabled. The project selects the appropriate definitions according to its build configuration.

CMake manages module dependency scanning, compilation of the module interface, and generation of the compiler-specific Binary Module Interface (BMI).

## Header and module interoperability

### Attach declarations to the global module

`FMT_ATTACH_TO_GLOBAL_MODULE` enables fmt's existing `extern "C++"` mechanism to attach declarations to the global module rather than to the named module `fmt`.

This allows declarations introduced by including fmt headers and corresponding declarations made available by importing the module to refer to the same C++ entities. The named module still provides the exported interface.

### Keep module-specific definitions private

```cmake
target_compile_definitions(fmt-module PRIVATE ${CPPdefinitions})
```

| Definition | Purpose | Visibility |
| --- | --- | --- |
| `FMT_MODULE` | Enable the module-specific implementation | `PRIVATE` |
| `FMT_IMPORT_STD` | Import the standard library module | `PRIVATE` |
| `FMT_ATTACH_TO_GLOBAL_MODULE` | Enable header/module interoperability | `PRIVATE` |
| `FMT_HEADER_ONLY` | Enable the header-only implementation | `INTERFACE` on the header-only target |

In particular, `FMT_IMPORT_STD` must not propagate to consumers. Otherwise, fmt headers may suppress necessary standard library includes when included before `import std`.

## Usage

### Header-only usage

```cmake
add_executable(header-only-test header-only-test.cc)
target_link_libraries(header-only-test PRIVATE fmt::fmt-header-only)
```

```cpp
#include <fmt/format.h>

auto main() -> int {
    fmt::print("Hello from fmt headers!\n");
}
```

### Named module usage

```cmake
add_executable(module-test module-test.cc)
target_link_libraries(module-test PRIVATE fmt::fmt-module)
```

```cpp
import std;
import fmt;

auto main() -> int {
    fmt::print("Hello from the fmt module!\n");
}
```

### Combined header and module usage

An application can include fmt headers before importing the named module. This is particularly important when a third-party library already includes fmt headers.

```cpp
// module-test: test the include of the header and the import of the module in
// the same translation unit

// NOTE: only to see what if already included from an other library header?
#include <fmt/format.h>

import std;
import std.compat;

import fmt;

// NOLINTNEXTLINE(bugprone-exception-escape)
auto main() -> int {
    constexpr std::string_view text{"constexpr"};
    fmt::print(text);
}
```

The application only needs to link against the module target:

```cmake
target_link_libraries(module-test PRIVATE fmt::fmt-module)
```

There is no need to link against `fmt::fmt-header-only` as well. The module target already provides the public headers and the compiled implementation.

**Including fmt headers does not necessarily mean using the header-only implementation.** In this mixed-mode example, `FMT_HEADER_ONLY` is not enabled. Combining the actual header-only implementation with the compiled module in the same translation unit is not demonstrated by this example.

## Header self-containment verification

CMake provides built-in support for verifying the self-containment of public and interface header sets through `VERIFY_INTERFACE_HEADER_SETS`.

The header-only target enables verification when fmt-module is built as a top-level project:

```cmake
set_target_properties(
    fmt-header-only
    PROPERTIES VERIFY_INTERFACE_HEADER_SETS ${PROJECT_IS_TOP_LEVEL}
)
```

To verify all header sets enabled for verification in the configured build tree, run:

```bash
cmake --build build --target all_verify_header_sets
```

Alternatively, verify only the fmt header-only target:

```bash
cmake --build build --target fmt-header-only_verify_interface_header_sets
```

Replace `build` with the binary directory of the selected CMake configure preset if necessary.

CMake generates a separate translation unit for each verified header and compiles it using the target's usage requirements, including `FMT_HEADER_ONLY`. This helps detect:

- Missing `#include` directives.
- Undeclared dependencies on other headers.
- Missing compile definitions.
- Platform-specific compilation problems.

Header verification is explicitly disabled for the module target:

```cmake
set_target_properties(
    fmt-module
    PROPERTIES VERIFY_INTERFACE_HEADER_SETS OFF
)
```

This allows the traditional header interface to be verified independently of the named module implementation. The verification targets are explicitly built on demand rather than as part of the default build.

## Architecture

```mermaid
flowchart TD
    A[fmt upstream sources] --> B[fmt::fmt-header-only]
    A --> C[fmt::fmt-module]
    B --> D[Header-only application]
    C --> E[Module-only application]
    C --> F[Mixed header and module application]
```

## Advantages

- Both targets use the same fmt source tree.
- The header-only target remains independent of C++ module support.
- Header self-containment can be verified independently using CMake's `all_verify_header_sets` target.
- The module target can use the C++23 standard library module.
- Applications can migrate incrementally from headers to named modules.
- CMake handles module dependencies and BMI generation.
- Module-specific preprocessor definitions do not propagate to consumers.
- Both targets can be provided by the same installed CMake package.

## Compiler support

Named module support depends on the compiler, standard library, and CMake configuration. The mixed-mode example is intended to validate header/module interoperability; consult the project's CI results for the tested compiler and platform combinations.

## References

- [fmt upstream project](https://github.com/fmtlib/fmt)
- [fmt-module PR #6](https://github.com/ClausKlein/fmt-module/pull/6)
- [CMake C++ modules documentation](https://cmake.org/cmake/help/latest/manual/cmake-cxxmodules.7.html)
- [CMake VERIFY_INTERFACE_HEADER_SETS documentation](https://cmake.org/cmake/help/latest/prop_tgt/VERIFY_INTERFACE_HEADER_SETS.html)
