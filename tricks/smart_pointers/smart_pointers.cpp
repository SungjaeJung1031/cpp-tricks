// Smart pointers: ownership patterns and the traps that leak or crash.
#include <cstdio>
#include <functional>
#include <memory>
#include <stdexcept>
#include <vector>

#include "check.hpp"

namespace {

int g_alive = 0;  // counts live objects so we can prove leaks and frees

// ---------------------------------------------------------------------------
// 1. unique_ptr: single owner, zero overhead, move-only
// ---------------------------------------------------------------------------
struct Widget {
  Widget() { ++g_alive; }
  ~Widget() { --g_alive; }
};

void unique_ptr_basics() {
  {
    auto w = std::make_unique<Widget>();
    auto w2 = std::move(w);  // ownership moves; w is now null
    CHECK(w == nullptr && w2 != nullptr);
    CHECK(g_alive == 1);
  }
  CHECK(g_alive == 0);

  // Custom deleter for C resources: the deleter type is part of the unique_ptr type.
  struct FileCloser {
    void operator()(std::FILE* f) const noexcept { std::fclose(f); }
  };
  std::unique_ptr<std::FILE, FileCloser> f(std::tmpfile());
  CHECK(f != nullptr);
}  // fclose runs here

// ---------------------------------------------------------------------------
// 2. TRAP: shared_ptr cycles (mutual references) never get freed
// ---------------------------------------------------------------------------
struct BadNode {
  std::shared_ptr<BadNode> other;
  BadNode() { ++g_alive; }
  ~BadNode() { --g_alive; }
};

void shared_ptr_cycle_leaks() {
  std::weak_ptr<BadNode> leaked;
  {
    auto a = std::make_shared<BadNode>();
    auto b = std::make_shared<BadNode>();
    a->other = b;
    b->other = a;  // a <-> b: each keeps the other's use_count at >= 1
    CHECK(a.use_count() == 2);
    leaked = a;
  }
  // Both locals are gone, but the objects still own each other.
  CHECK(g_alive == 2);  // LEAKED. LeakSanitizer would report this at exit.

  // Break the cycle by hand so the test itself is clean. Real code needs the fix below.
  leaked.lock()->other.reset();
  CHECK(g_alive == 0);
}

// FIX: break the cycle with weak_ptr on the "back" edge.
struct Parent;
struct Child {
  std::weak_ptr<Parent> parent;  // non-owning back reference
  Child() { ++g_alive; }
  ~Child() { --g_alive; }
};
struct Parent {
  std::vector<std::shared_ptr<Child>> children;  // owning forward references
  Parent() { ++g_alive; }
  ~Parent() { --g_alive; }
};

void weak_ptr_breaks_cycle() {
  {
    auto p = std::make_shared<Parent>();
    auto c = std::make_shared<Child>();
    c->parent = p;
    p->children.push_back(c);

    // Use a weak_ptr by locking it; this yields null once the owner is gone.
    if (auto parent = c->parent.lock()) {
      CHECK(parent->children.size() == 1);
    }
    CHECK(p.use_count() == 1);  // the weak_ptr doesn't count
  }
  CHECK(g_alive == 0);  // everything freed
}

// ---------------------------------------------------------------------------
// 3. TRAP: a lambda that captures its owner's shared_ptr is also a cycle
// ---------------------------------------------------------------------------
struct Button : std::enable_shared_from_this<Button> {
  std::function<void()> on_click;
  int clicks = 0;
  Button() { ++g_alive; }
  ~Button() { --g_alive; }

  void wire_up_leaky() {
    auto self = shared_from_this();
    on_click = [self] { ++self->clicks; };  // Button owns lambda owns Button
  }
  void wire_up_safe() {
    std::weak_ptr<Button> weak = weak_from_this();
    on_click = [weak] {
      if (auto self = weak.lock()) ++self->clicks;
    };
  }
};

void lambda_capture_cycle() {
  std::weak_ptr<Button> leaked;
  {
    auto b = std::make_shared<Button>();
    b->wire_up_leaky();
    b->on_click();
    leaked = b;
  }
  CHECK(g_alive == 1);                 // LEAKED
  leaked.lock()->on_click = nullptr;  // drop the lambda: the cycle is broken
  CHECK(g_alive == 0);

  {
    auto b = std::make_shared<Button>();
    b->wire_up_safe();
    b->on_click();
    CHECK(b->clicks == 1);
  }
  CHECK(g_alive == 0);  // freed
}

// ---------------------------------------------------------------------------
// 4. TRAP: shared_from_this() on an object not owned by a shared_ptr
// ---------------------------------------------------------------------------
void shared_from_this_requires_owner() {
  Button on_stack;
  bool threw = false;
  try {
    (void)on_stack.shared_from_this();  // no shared_ptr owns it
  } catch (const std::bad_weak_ptr&) {
    threw = true;  // C++17 and later: throws instead of undefined behavior
  }
  CHECK(threw);
  // Related trap (not run, it's UB): two shared_ptrs built from the same raw pointer
  //   Widget* raw = new Widget;
  //   std::shared_ptr<Widget> a(raw), b(raw);  // two control blocks -> double delete
}

// ---------------------------------------------------------------------------
// 5. Aliasing constructor: share ownership of the whole, point at a part
// ---------------------------------------------------------------------------
struct Engine { int hp = 300; };
struct Car {
  Engine engine;
  Car() { ++g_alive; }
  ~Car() { --g_alive; }
};

void aliasing_constructor() {
  std::shared_ptr<Engine> engine;
  {
    auto car = std::make_shared<Car>();
    engine = std::shared_ptr<Engine>(car, &car->engine);  // keeps the Car alive
  }
  CHECK(g_alive == 1);  // the Car is still alive because engine shares its ownership
  CHECK(engine->hp == 300);
  engine.reset();
  CHECK(g_alive == 0);
}

}  // namespace

int main() {
  unique_ptr_basics();
  shared_ptr_cycle_leaks();
  weak_ptr_breaks_cycle();
  lambda_capture_cycle();
  shared_from_this_requires_owner();
  aliasing_constructor();
  return 0;
}
