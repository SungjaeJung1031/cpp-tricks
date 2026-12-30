# cpp-tricks

[![CI](https://github.com/SungjaeJung1031/cpp-tricks/actions/workflows/ci.yml/badge.svg)](https://github.com/SungjaeJung1031/cpp-tricks/actions/workflows/ci.yml)

C++ techniques and traps I find useful in real codebases. Each one has a README explaining the
problem, the trick, and when not to use it, plus a self-checking `.cpp` example built and run in CI
with GCC and Clang, with and without ASan/UBSan.

## Tricks

| Topic | What it covers |
|---|---|
| [X-Macros (List Macros / Supermacros)](tricks/x_macros) | One list that generates an enum, its count, string conversions, lookup tables, and struct fields |
| [Smart pointers and their traps](tricks/smart_pointers) | `unique_ptr`/`shared_ptr`/`weak_ptr`, mutual-reference cycles, lambda capture cycles, `shared_from_this`, aliasing constructor |
| [Template metaprogramming](tricks/template_metaprogramming) | Traits, SFINAE vs `if constexpr` vs concepts, fold expressions, type lists, CRTP |
| [Value categories](tricks/value_categories) | lvalue, xvalue, prvalue, overload choice, forwarding references, `std::forward`, dangling references |
| [Keywords that are easy to get wrong](tricks/keywords) | `constexpr`/`consteval`/`constinit`, `inline`, `static`, `mutable`, `explicit`, `noexcept`, `decltype(auto)`, `volatile` |

## Build

```sh
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
```

Requires CMake 3.20+ and GCC 11+ or Clang 14+.

## License

MIT
