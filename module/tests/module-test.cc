// module-test: test the include of the header and the import of the module in
// the same translation unit

// NOTE: only to see what if already included from an other library header?
// FIXME: GCC 15 on Linux fails to merge declarations from headers and modules.
#if !(defined(__linux__) && defined(__GNUC__) && !defined(__clang__) && \
      __GNUC__ == 15)
#  include <fmt/format.h>
#endif

#include <string_view>

import std;
import std.compat;

import fmt;

// NOLINTNEXTLINE(bugprone-exception-escape)
auto main() -> int {
  constexpr std::string_view text{"constexpr"};
  fmt::print(text);
}
