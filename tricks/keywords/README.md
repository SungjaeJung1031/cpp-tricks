# C++ keywords that are easy to get wrong

Each keyword below is demonstrated in [`keywords.cpp`](keywords.cpp), with checks that run in CI.

| Keyword | What it really means | Common mistake |
|---|---|---|
| `constexpr` | *Can* be evaluated at compile time | Assuming it always is. It only must when used in a constant expression |
| `consteval` (C++20) | *Must* be evaluated at compile time | Calling it with a run-time value (compile error) |
| `constinit` (C++20) | Static variable initialized at compile time, still mutable | Confusing it with `const`. It fixes the static initialization order problem |
| `inline` | "May be defined in many translation units" (ODR), not "please inline" | Using it as a performance hint. C++17 inline variables make header constants safe |
| `static` | Three meanings: local persistent variable, internal linkage, per-class member | Mixing them up. Prefer an unnamed namespace for internal linkage |
| `mutable` | Member that can change in a `const` object | Hiding real state changes. Use it for caches and mutexes only |
| `explicit` | Constructor/conversion can't be used implicitly | Forgetting it on single-argument constructors (`Meters m = 3.0;`) |
| `noexcept` | A promise the type system can check | Leaving it off move constructors: `std::vector` then **copies** on reallocation |
| `auto` / `decltype(auto)` | `auto` decays (drops `&` and top-level `const`); `decltype(auto)` keeps the exact type | Returning `auto` from a function meant to return a reference |
| `volatile` | Don't optimize away these memory accesses | Using it for thread synchronization. It gives no atomicity or ordering; use `std::atomic` |

The `noexcept` row is the one with the biggest performance impact in practice: the example shows
`std::vector<SlowMove>` making 4 copies on a single reallocation where `std::vector<FastMove>`
makes none.
