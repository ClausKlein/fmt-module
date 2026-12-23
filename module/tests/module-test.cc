// module-test: test the include of the header and the import of the module in
// the same translation unit

// NOTE: only to see what if already included from an other library header?
#include <fmt/format.h>

#include <string_view>

// TODO(CK): import std;
// TODO(CK): import std.compat;

import fmt;

// NOLINTNEXTLINE(bugprone-exception-escape)
auto main() -> int {
  constexpr std::string_view text{"constexpr"};
  fmt::print(text);
}
