# Value categories: lvalues, rvalues and forwarding

Whether an expression may be moved from, how to ask the compiler, and what `std::forward` does.
Post: <https://sungjaejung1031.github.io/blog/cpp-topics/cpp-techniques/value-categories>

| Category | Identity | Can be moved from | Examples | `decltype((e))` |
|---|---|---|---|---|
| lvalue | yes | no | `s`, `v[0]`, `++i`, `"text"` | `T&` |
| xvalue | yes | yes | `std::move(s)`, `Point{}.x` | `T&&` |
| prvalue | no | yes | `42`, `i++`, `make()` | `T` |

[`value_categories.cpp`](value_categories.cpp) checks:

- the category of common expressions, at compile time
- which of `T&`, `const T&` and `T&&` is chosen for each category
- that a named `T&&` parameter is an lvalue
- copies and moves when a template passes its argument on by name, with `std::move`, and with
  `std::forward`: only `std::forward` copies lvalues and moves rvalues
- reference collapsing, a minimal `my_forward`, and `T&&` parameters that aren't forwarding references
- traps: `std::move` on a `const` object, and references to temporaries passed through a function
