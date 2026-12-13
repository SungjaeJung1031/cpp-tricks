// X-Macros (a.k.a. List Macros / Supermacros): define a list once, expand it many ways.
#include <array>
#include <cstddef>
#include <optional>
#include <string_view>

#include "check.hpp"

// 1. The single source of truth. Each entry is X(name, value, description).
#define COLOR_LIST(X)            \
  X(Red, 0xFF0000, "warm")       \
  X(Green, 0x00FF00, "natural")  \
  X(Blue, 0x0000FF, "cool")

// 2. Expansion #1: the enum
enum class Color {
#define X(name, value, desc) name,
  COLOR_LIST(X)
#undef X
};

// 3. Expansion #2: the count, always in sync
constexpr std::size_t kColorCount = 0
#define X(name, value, desc) +1
    COLOR_LIST(X)
#undef X
    ;

// 4. Expansion #3: enum -> string
constexpr std::string_view to_string(Color c) {
  switch (c) {
#define X(name, value, desc) \
  case Color::name:          \
    return #name;
    COLOR_LIST(X)
#undef X
  }
  return "?";
}

// 5. Expansion #4: string -> enum
constexpr std::optional<Color> from_string(std::string_view s) {
#define X(name, value, desc) \
  if (s == #name) return Color::name;
  COLOR_LIST(X)
#undef X
  return std::nullopt;
}

// 6. Expansion #5: a table of associated data
struct ColorInfo {
  std::string_view name;
  unsigned rgb;
  std::string_view description;
};
constexpr std::array<ColorInfo, kColorCount> kColorTable{{
#define X(name, value, desc) {#name, value, desc},
    COLOR_LIST(X)
#undef X
}};

// 7. The same idea for struct fields: generate members and a visitor from one list.
#define CONFIG_FIELDS(X) \
  X(int, threads, 4)     \
  X(double, timeout_s, 1.5)

struct Config {
#define X(type, name, def) type name = def;
  CONFIG_FIELDS(X)
#undef X

  template <class F>
  void for_each_field(F&& f) const {
#define X(type, name, def) f(#name, name);
    CONFIG_FIELDS(X)
#undef X
  }
};

int main() {
  static_assert(kColorCount == 3);
  static_assert(to_string(Color::Green) == "Green");
  static_assert(from_string("Blue") == Color::Blue);
  static_assert(!from_string("Purple").has_value());
  static_assert(kColorTable[0].rgb == 0xFF0000);

  CHECK(kColorTable[2].description == "cool");

  Config cfg;
  int fields = 0;
  cfg.for_each_field([&](std::string_view name, auto value) {
    ++fields;
    if (name == "threads") CHECK(value == 4);
  });
  CHECK(fields == 2);

  // Adding X(Yellow, 0xFFFF00, "bright") to COLOR_LIST updates the enum, the count,
  // both conversions, and the table at once. That is the whole point of the trick.
  return 0;
}
