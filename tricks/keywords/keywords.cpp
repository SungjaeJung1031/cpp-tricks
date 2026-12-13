// C++ keywords that are easy to misunderstand, each with a short demonstration.
#include <atomic>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "check.hpp"

// constexpr: CAN run at compile time. consteval: MUST. constinit: initialized at compile time,
// but the variable stays mutable.
constexpr int square(int x) { return x * x; }
consteval int cube(int x) { return x * x * x; }
constinit int g_counter = square(4);  // no static-initialization-order problems

// inline (C++17 inline variables): one definition shared across translation units, safe in headers
inline const std::string kAppName = "demo";

// static has three different meanings
namespace {
int next_id() {
  static int id = 0;  // (1) local static: initialized once, thread-safe since C++11, keeps its value
  return ++id;
}
}  // namespace (an unnamed namespace replaces (2) "static at namespace scope": internal linkage)
struct Registry {
  static inline int instances = 0;  // (3) static member: one per class, not per object
  Registry() { ++instances; }
};

// mutable: may change even in a const object. Use for caches and mutexes, not for logical state.
class Circle {
 public:
  explicit Circle(double r) : r_(r) {}
  double area() const {
    if (!cached_) {
      area_ = 3.14159 * r_ * r_;
      cached_ = true;
    }
    return area_;
  }

 private:
  double r_;
  mutable double area_ = 0.0;
  mutable bool cached_ = false;
};

// explicit: stops surprising implicit conversions
struct Meters {
  explicit Meters(double v) : value(v) {}
  double value;
};
double twice(Meters m) { return 2 * m.value; }
static_assert(!std::is_convertible_v<double, Meters>);  // twice(3.0) won't compile

// noexcept: a promise the type system can see. std::vector moves elements on reallocation only
// if the move constructor is noexcept; otherwise it copies to keep the strong exception guarantee.
struct FastMove {
  FastMove() = default;
  FastMove(const FastMove&) { ++copies; }
  FastMove(FastMove&&) noexcept {}
  static inline int copies = 0;
};
struct SlowMove {
  SlowMove() = default;
  SlowMove(const SlowMove&) { ++copies; }
  SlowMove(SlowMove&&) {}  // not noexcept
  static inline int copies = 0;
};

// auto vs decltype: auto drops references and top-level const; decltype(auto) keeps them
int g_value = 1;
int& ref_to_value() { return g_value; }
auto by_auto() { return ref_to_value(); }                    // returns int (a copy)
decltype(auto) by_decltype_auto() { return ref_to_value(); }  // returns int&
static_assert(std::is_same_v<decltype(by_auto()), int>);
static_assert(std::is_same_v<decltype(by_decltype_auto()), int&>);

int main() {
  static_assert(square(3) == 9);
  static_assert(cube(2) == 8);
  int runtime = 5;
  CHECK(square(runtime) == 25);  // constexpr also works at run time
  // cube(runtime);              // error: consteval needs a constant
  g_counter++;                   // constinit doesn't mean const
  CHECK(g_counter == 17);

  CHECK(kAppName == "demo");
  CHECK(next_id() == 1 && next_id() == 2);
  Registry a, b;
  CHECK(Registry::instances == 2);

  const Circle c(1.0);
  CHECK(c.area() > 3.14 && c.area() < 3.15);

  CHECK(twice(Meters{2.0}) == 4.0);

  std::vector<FastMove> fast(4);
  fast.reserve(fast.capacity() + 1);  // force reallocation
  std::vector<SlowMove> slow(4);
  slow.reserve(slow.capacity() + 1);
  CHECK(FastMove::copies == 0);  // moved
  CHECK(SlowMove::copies == 4);  // copied, because the move might throw

  by_decltype_auto() = 42;
  CHECK(g_value == 42);

  // volatile is NOT for threads: it prevents the compiler from removing accesses
  // (memory-mapped I/O, signal handlers), but gives no atomicity or ordering.
  // For data shared between threads use std::atomic.
  std::atomic<int> shared{0};
  shared.fetch_add(1);
  CHECK(shared.load() == 1);
  return 0;
}
