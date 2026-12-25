// Header-only configuration test

// NOTE: only to see what if already included from an other header?
// TODO(CK): #include <fmt/format.h>

#include "fmt/base.h"
#include "fmt/ostream.h"

// NOLINTNEXTLINE(bugprone-exception-escape)
auto main() -> int {
  constexpr std::string_view text{"constexpr"};
  fmt::print(text);
}
