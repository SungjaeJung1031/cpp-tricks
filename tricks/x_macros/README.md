# X-Macros (List Macros, Supermacros)

**Problem:** an enum, its string names, its count, and a table of related data have to stay in sync.
Add a value in one place, forget another, and you get a silent bug.

**Trick:** write the list once as a macro that takes another macro `X`, then expand it as many
times as you need with different definitions of `X`.

```cpp
#define COLOR_LIST(X)           \
  X(Red,   0xFF0000, "warm")    \
  X(Green, 0x00FF00, "natural") \
  X(Blue,  0x0000FF, "cool")

enum class Color {
#define X(name, value, desc) name,
  COLOR_LIST(X)
#undef X
};

constexpr std::string_view to_string(Color c) {
  switch (c) {
#define X(name, value, desc) case Color::name: return #name;
    COLOR_LIST(X)
#undef X
  }
  return "?";
}
```

The example in [`x_macros.cpp`](x_macros.cpp) generates, from one list: the enum, the count,
enum-to-string, string-to-enum, a `constexpr` lookup table, and (with a second list) struct
fields plus a field visitor for serialization or logging.

## Where it's used in practice

- Error codes with messages, opcode tables in interpreters and emulators
- Command-line options, configuration fields, and serialization
- Register maps and protocol message definitions in embedded code

## Tips and pitfalls

- **Always `#undef X`** after each expansion, so the next one can redefine it.
- **Name the parameter macro** (`COLOR_LIST(X)`) rather than relying on a global `X`. It avoids
  clashes and lets you pass differently named macros.
- **Keep entries simple.** Commas inside an argument (like `std::map<int, int>`) break macro
  argument parsing; wrap such types in a `using` alias first.
- **Debuggability:** compiler errors point at the expansion site. `-E` (GCC/Clang) shows the
  preprocessed output when something goes wrong.
- **Alternatives:** C++26 static reflection will cover many of these uses. Libraries like
  `magic_enum` handle enum-to-string today using compiler tricks, with limits on value ranges.
