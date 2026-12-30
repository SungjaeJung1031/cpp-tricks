// Value categories: lvalues, xvalues, prvalues, what binds to what, and std::forward.
// Post: https://sungjaejung1031.github.io/blog/cpp-topics/cpp-techniques/value-categories
#include <cstdio>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#include "check.hpp"

// --- 1. Ask the compiler -------------------------------------------------------------------
// decltype((e)) is T& for an lvalue, T&& for an xvalue and plain T for a prvalue.
template <class T>
constexpr std::string_view category = "prvalue";
template <class T>
constexpr std::string_view category<T&> = "lvalue";
template <class T>
constexpr std::string_view category<T&&> = "xvalue";

#define CATEGORY(e) category<decltype((e))>

std::string make() { return "made"; }

struct Point {
  int x = 0;
};

void categories() {
  std::string s = "hello";
  std::string&& r = std::move(s);
  int i = 0;
  std::vector<int> v{1, 2, 3};

  static_assert(CATEGORY(s) == "lvalue");
  static_assert(CATEGORY(v[0]) == "lvalue");
  static_assert(CATEGORY(++i) == "lvalue");
  static_assert(CATEGORY("text") == "lvalue");  // a string literal is an array with an address
  static_assert(CATEGORY(r) == "lvalue");       // a name, whatever its type

  static_assert(CATEGORY(42) == "prvalue");
  static_assert(CATEGORY(i++) == "prvalue");
  static_assert(CATEGORY(i + 1) == "prvalue");
  static_assert(CATEGORY(make()) == "prvalue");

  static_assert(CATEGORY(std::move(s)) == "xvalue");
  static_assert(CATEGORY(Point{}.x) == "xvalue");  // a member of a temporary

  // Without the inner parentheses, decltype gives the declared type of the name.
  static_assert(std::is_same_v<decltype(r), std::string&&>);
  static_assert(std::is_same_v<decltype((r)), std::string&>);

  CHECK(&r == &s);  // r is a second name for s; nothing has moved
  CHECK(s == "hello");
  CHECK(i == 0);  // decltype never evaluates its operand
  CHECK(v.size() == 3);
}

// --- 2. Which overload runs ----------------------------------------------------------------
std::string_view which(std::string&) { return "string&"; }
std::string_view which(const std::string&) { return "const string&"; }
std::string_view which(std::string&&) { return "string&&"; }

void overloads() {
  std::string s = "a";
  const std::string c = "b";
  CHECK(which(s) == "string&");
  CHECK(which(c) == "const string&");
  CHECK(which(make()) == "string&&");
  CHECK(which(std::move(s)) == "string&&");
  CHECK(which(std::move(c)) == "const string&");  // const string&& can't bind to string&&
}

// --- 3. A named T&& is an lvalue -----------------------------------------------------------
std::string_view pass_name(std::string&& s) { return which(s); }
std::string_view pass_moved(std::string&& s) { return which(std::move(s)); }

void named_rvalue_reference() {
  CHECK(pass_name(make()) == "string&");
  CHECK(pass_moved(make()) == "string&&");
}

// --- 4. Forwarding references --------------------------------------------------------------
// Counts how it was made, and remembers whether something moved out of it.
struct Tracer {
  static inline int copies = 0;
  static inline int moves = 0;
  bool emptied = false;

  Tracer() = default;
  Tracer(const Tracer&) { ++copies; }
  Tracer(Tracer&& other) noexcept {
    ++moves;
    other.emptied = true;
  }
};

template <class T>
void store_name(std::vector<Tracer>& out, T&& x) {
  out.push_back(x);
}
template <class T>
void store_move(std::vector<Tracer>& out, T&& x) {
  out.push_back(std::move(x));
}
template <class T>
void store_forward(std::vector<Tracer>& out, T&& x) {
  out.push_back(std::forward<T>(x));
}

// Storing the same argument twice: copy first, forward at the last use.
template <class T>
void store_twice(std::vector<Tracer>& out, T&& x) {
  out.push_back(x);
  out.push_back(std::forward<T>(x));
}

struct Result {
  int copies, moves;
  bool emptied;
  bool operator==(const Result&) const = default;
};

template <class F>
Result run(F f) {
  std::vector<Tracer> out;
  out.reserve(2);  // no reallocation, so only push_back itself is counted
  Tracer t;
  Tracer::copies = Tracer::moves = 0;
  f(out, t);
  return {Tracer::copies, Tracer::moves, t.emptied};
}

void forwarding() {
  using V = std::vector<Tracer>;
  const Result r[] = {
      run([](V& out, Tracer& t) { store_name(out, t); }),
      run([](V& out, Tracer& t) { store_name(out, std::move(t)); }),
      run([](V& out, Tracer& t) { store_move(out, t); }),
      run([](V& out, Tracer& t) { store_move(out, std::move(t)); }),
      run([](V& out, Tracer& t) { store_forward(out, t); }),
      run([](V& out, Tracer& t) { store_forward(out, std::move(t)); }),
  };
  const char* names[] = {"name, lvalue",         "name, rvalue",    "std::move, lvalue",
                         "std::move, rvalue",    "forward, lvalue", "forward, rvalue"};
  for (int k = 0; k < 6; ++k)
    std::printf("  %-18s copies %d  moves %d  caller's object emptied: %s\n", names[k], r[k].copies,
                r[k].moves, r[k].emptied ? "yes" : "no");

  CHECK((r[0] == Result{1, 0, false}));
  CHECK((r[1] == Result{1, 0, false}));  // an rvalue came in, and it was copied
  CHECK((r[2] == Result{0, 1, true}));   // the caller never wrote std::move
  CHECK((r[3] == Result{0, 1, true}));
  CHECK((r[4] == Result{1, 0, false}));
  CHECK((r[5] == Result{0, 1, true}));

  CHECK((run([](V& out, Tracer& t) { store_twice(out, t); }) == Result{2, 0, false}));
  CHECK((run([](V& out, Tracer& t) { store_twice(out, std::move(t)); }) == Result{1, 1, true}));
}

// What T is deduced as.
template <class T>
constexpr bool deduced_lvalue(T&&) {
  return std::is_lvalue_reference_v<T>;
}

// Reference collapsing: && only survives when both are &&.
template <class T>
using AddRR = T&&;
static_assert(std::is_same_v<AddRR<int>, int&&>);
static_assert(std::is_same_v<AddRR<int&>, int&>);
static_assert(std::is_same_v<AddRR<int&&>, int&&>);

// std::forward, reduced to its core.
template <class T>
constexpr T&& my_forward(std::remove_reference_t<T>& x) noexcept {
  return static_cast<T&&>(x);
}

template <class T>
std::string_view relay(T&& x) {
  return which(my_forward<T>(x));
}

// Looks like a forwarding reference, but isn't: the parameter must be exactly T&&, with T deduced
// by this call.
template <class T>
void take_vector(std::vector<T>&&) {}
template <class T>
struct Box {
  void put(T&&) {}
};
template <class T>
void take_const(const T&&) {}
template <class V>
concept take_const_accepts = requires(V&& v) { take_const(static_cast<V&&>(v)); };
std::string_view take_any(auto&& x) { return which(std::forward<decltype(x)>(x)); }
template <class V>
concept take_vector_accepts = requires(V&& v) { take_vector(static_cast<V&&>(v)); };
template <class V>
concept box_accepts = requires(Box<std::string> b, V&& v) { b.put(static_cast<V&&>(v)); };

void deduction() {
  std::string s = "a";
  const std::string c = "b";
  CHECK(deduced_lvalue(s));
  CHECK(!deduced_lvalue(make()));

  CHECK(relay(s) == "string&");
  CHECK(relay(c) == "const string&");
  CHECK(relay(make()) == "string&&");

  static_assert(take_vector_accepts<std::vector<int>>);
  static_assert(!take_vector_accepts<std::vector<int>&>);
  static_assert(take_const_accepts<int>);
  static_assert(!take_const_accepts<int&>);
  CHECK(take_any(s) == "string&");
  CHECK(take_any(make()) == "string&&");
  static_assert(box_accepts<std::string>);
  static_assert(!box_accepts<std::string&>);
}

// --- 5. Traps ------------------------------------------------------------------------------
struct Pinned {  // can't be copied or moved
  Pinned() = default;
  Pinned(const Pinned&) = delete;
};
Pinned make_pinned() { return Pinned{}; }

const std::string& longer(const std::string& a, const std::string& b) {
  return a.size() < b.size() ? b : a;
}

void traps() {
  // std::move on a const object copies.
  const Tracer c;
  Tracer::copies = Tracer::moves = 0;
  Tracer d = std::move(c);
  CHECK(Tracer::copies == 1 && Tracer::moves == 0);
  CHECK(!d.emptied);

  // A prvalue initializes the object directly, so no copy or move constructor is needed (C++17).
  Pinned p = make_pinned();
  (void)p;

  // Binding a reference directly to a temporary extends its life to that of the reference.
  const std::string& ok = make() + "!";
  CHECK(ok == "made!");

  // Through a function it doesn't: this must be a value, not a const std::string&.
  std::string fine = longer(make(), std::string("a longer string"));
  CHECK(fine == "a longer string");
}

int main() {
  categories();
  overloads();
  named_rvalue_reference();
  forwarding();
  deduction();
  traps();
  std::puts("value_categories: OK");
}
