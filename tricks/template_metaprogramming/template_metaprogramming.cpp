// Template metaprogramming: computing with types at compile time,
// from the classic C++98 tools to the C++17/20 replacements.
#include <concepts>
#include <cstddef>
#include <string>
#include <type_traits>
#include <vector>

#include "check.hpp"

// ---------------------------------------------------------------------------
// 1. Compile-time values: template recursion (old) vs constexpr (modern)
// ---------------------------------------------------------------------------
template <unsigned N>
struct Factorial : std::integral_constant<unsigned long long, N * Factorial<N - 1>::value> {};
template <>
struct Factorial<0> : std::integral_constant<unsigned long long, 1> {};  // base case

constexpr unsigned long long factorial(unsigned n) { return n == 0 ? 1 : n * factorial(n - 1); }

static_assert(Factorial<10>::value == 3'628'800);
static_assert(factorial(10) == 3'628'800);  // same result, ordinary code

// ---------------------------------------------------------------------------
// 2. Type traits: a "function" from types to values, built by specialization
// ---------------------------------------------------------------------------
template <class T>
struct is_vector : std::false_type {};  // primary template: the default answer
template <class T, class A>
struct is_vector<std::vector<T, A>> : std::true_type {};  // partial specialization: the match
template <class T>
inline constexpr bool is_vector_v = is_vector<T>::value;

static_assert(is_vector_v<std::vector<int>>);
static_assert(!is_vector_v<int>);

// A trait that maps a type to another type
template <class T>
struct remove_all_pointers { using type = T; };
template <class T>
struct remove_all_pointers<T*> { using type = typename remove_all_pointers<T>::type; };

static_assert(std::is_same_v<remove_all_pointers<int***>::type, int>);

// ---------------------------------------------------------------------------
// 3. Choosing an implementation by type: SFINAE -> if constexpr -> concepts
// ---------------------------------------------------------------------------
// C++11 SFINAE: the overload drops out when enable_if_t has no ::type
template <class T, std::enable_if_t<std::is_integral_v<T>, int> = 0>
constexpr const char* kind_sfinae(T) { return "integral"; }
template <class T, std::enable_if_t<std::is_floating_point_v<T>, int> = 0>
constexpr const char* kind_sfinae(T) { return "floating"; }

// C++17 if constexpr: one function, the untaken branch isn't instantiated
template <class T>
constexpr const char* kind_if_constexpr(T) {
  if constexpr (std::is_integral_v<T>) return "integral";
  else if constexpr (std::is_floating_point_v<T>) return "floating";
  else return "other";
}

// C++20 concepts: the constraint is part of the signature and reads like English
constexpr const char* kind_concept(std::integral auto) { return "integral"; }
constexpr const char* kind_concept(std::floating_point auto) { return "floating"; }

// Detect a member: "does T have .size()?"
template <class T>
concept HasSize = requires(const T& t) {
  { t.size() } -> std::convertible_to<std::size_t>;
};
static_assert(HasSize<std::string>);
static_assert(!HasSize<int>);

// ---------------------------------------------------------------------------
// 4. Variadic templates and fold expressions (C++17)
// ---------------------------------------------------------------------------
template <class... Ts>
constexpr auto sum(Ts... xs) { return (xs + ... + 0); }  // right fold with identity 0

template <class T, class... Ts>
inline constexpr bool is_one_of_v = (std::is_same_v<T, Ts> || ...);

static_assert(sum(1, 2, 3, 4) == 10);
static_assert(sum() == 0);
static_assert(is_one_of_v<int, char, int, double>);
static_assert(!is_one_of_v<float, char, int, double>);

// ---------------------------------------------------------------------------
// 5. Type lists: compute over a list of types
// ---------------------------------------------------------------------------
template <class... Ts>
struct TypeList {
  static constexpr std::size_t size = sizeof...(Ts);
};

template <class T, class List>
struct IndexOf;
template <class T, class... Rest>
struct IndexOf<T, TypeList<T, Rest...>> : std::integral_constant<std::size_t, 0> {};
template <class T, class U, class... Rest>
struct IndexOf<T, TypeList<U, Rest...>>
    : std::integral_constant<std::size_t, 1 + IndexOf<T, TypeList<Rest...>>::value> {};

using Msgs = TypeList<int, double, std::string>;
static_assert(Msgs::size == 3);
static_assert(IndexOf<std::string, Msgs>::value == 2);  // e.g. a message type id

// ---------------------------------------------------------------------------
// 6. CRTP: static polymorphism without virtual calls
// ---------------------------------------------------------------------------
template <class Derived>
struct Shape {
  constexpr double area() const { return static_cast<const Derived&>(*this).area_impl(); }
};
struct Square : Shape<Square> {
  double side;
  constexpr explicit Square(double s) : side(s) {}
  constexpr double area_impl() const { return side * side; }
};
static_assert(Square{3.0}.area() == 9.0);

int main() {
  // Everything above was checked at compile time; these run-time checks just
  // confirm the three dispatch styles agree.
  CHECK(std::string(kind_sfinae(1)) == "integral");
  CHECK(std::string(kind_if_constexpr(1.0)) == "floating");
  CHECK(std::string(kind_if_constexpr("x")) == "other");
  CHECK(std::string(kind_concept(2.5f)) == "floating");
  return 0;
}
