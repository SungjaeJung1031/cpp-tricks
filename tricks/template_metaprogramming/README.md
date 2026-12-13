# Template metaprogramming

Template metaprogramming (TMP) uses the compiler as an interpreter: templates are functions,
types and compile-time constants are the values, and specialization is the `if`. Most of the
examples in [`template_metaprogramming.cpp`](template_metaprogramming.cpp) are checked with
`static_assert`, so if it compiles, they're correct.

The big story of modern C++ is that each classic TMP trick now has a simpler replacement:

| Goal | Classic (C++98/11) | Modern |
|---|---|---|
| Compute a value at compile time | Recursive template (`Factorial<N>::value`) | `constexpr` / `consteval` function |
| Pick an overload by type | SFINAE with `std::enable_if_t` | Concepts (`std::integral auto`), `requires` |
| Branch inside a function by type | Tag dispatch, overloads | `if constexpr` |
| Check "does T have member X?" | `decltype` + `std::void_t` detection idiom | `requires` expression in a `concept` |
| Loop over a parameter pack | Recursive variadic templates | Fold expressions `(xs + ...)` |

## The building blocks

1. **Traits by specialization.** A primary template gives the default answer, a (partial)
   specialization gives the special case: `is_vector<T>` is `false_type` unless `T` matches
   `std::vector<T, A>`. This is how most of `<type_traits>` is built.
2. **Type-to-type functions.** A nested `using type = ...` returns a type, recursion handles
   nesting (`remove_all_pointers<int***>::type` is `int`).
3. **Variadic packs and folds.** `(std::is_same_v<T, Ts> || ...)` asks "is `T` in this list?" in one
   line.
4. **Type lists.** `TypeList<int, double, std::string>` plus `IndexOf` turns a type into a stable
   integer id, useful for message dispatch or variant-like containers.
5. **CRTP.** `struct Square : Shape<Square>` lets the base call the derived class's methods with no
   virtual call, which the compiler can inline.

## When to use it, and when not to

- **Prefer `constexpr` functions and concepts** for new code. They read like normal C++, give far
  better error messages, and compile faster.
- **Reach for traits and type lists** when you need to compute *types*, not values: picking a
  storage type, building dispatch tables, or generic serialization.
- **Watch compile times.** Deep template recursion instantiates many types; fold expressions and
  `constexpr` code are usually much cheaper.
- **Keep error messages in mind.** Constrain public templates with concepts so a misuse fails at
  the call site, not 40 lines deep.
