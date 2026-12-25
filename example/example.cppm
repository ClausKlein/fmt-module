//
// usage: g++-16 -std=c++23 -fmodules-ts -x c++ -c example.cppm
//
export module example;

extern "C++" {

namespace detail {

// FIXME: as a workaround uncomment next line:
// inline
constexpr bool is_big_endian = false;

}  // namespace detail

export template <typename T>
inline constexpr auto convert(T value) noexcept -> T {
  if (detail::is_big_endian) {
    return -value;
  }
  return value;
}
}
