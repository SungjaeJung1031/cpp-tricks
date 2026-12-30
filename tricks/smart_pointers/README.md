# Smart pointers: ownership and the traps

Runnable, self-checking examples are in [`smart_pointers.cpp`](smart_pointers.cpp). The two leak
demos create a real cycle, prove it with an object counter, then break it by hand.

## Which one to use

| Pointer | Ownership | Cost | Use when |
|---|---|---|---|
| `std::unique_ptr<T>` | Exactly one owner, move-only | Same as a raw pointer | The default for heap ownership |
| `std::shared_ptr<T>` | Shared, reference counted | Control block + atomic inc/dec on copy | Lifetime really is shared and has no single clear owner |
| `std::weak_ptr<T>` | None, observes a `shared_ptr` | Control block reference | Back references, caches, observers, breaking cycles |
| `T*` / `T&` | None | None | Non-owning access where the lifetime is guaranteed by the caller |

Create them with `std::make_unique` / `std::make_shared`: one allocation for `make_shared`, and no
leak if a constructor argument throws.

## Traps

### 1. Mutual references (`shared_ptr` cycles) leak

```cpp
a->other = b;
b->other = a;  // each keeps the other's use_count >= 1, so neither is ever destroyed
```

Reference counting can't collect cycles. **Fix:** decide which edge is owning and make the other a
`std::weak_ptr`. Typical case: parent owns children with `shared_ptr` (or better, `unique_ptr`),
children point back with `weak_ptr` (or a raw pointer if the parent always outlives them).

### 2. Lambdas that capture `shared_from_this()` are cycles too

An object that stores a callback capturing its own `shared_ptr` owns itself. This is common with
event handlers, timers and async I/O. **Fix:** capture `weak_from_this()` and `lock()` inside the
callback.

### 3. `shared_from_this()` needs an existing owner

Calling it on an object that no `shared_ptr` owns throws `std::bad_weak_ptr` (C++17). Calling it in
the constructor fails the same way, because the owning `shared_ptr` doesn't exist yet.

### 4. Never create two `shared_ptr`s from the same raw pointer

`std::shared_ptr<T> a(raw), b(raw);` makes two control blocks, so the object is deleted twice.
Copy the `shared_ptr` instead, or use `shared_from_this()`.

### 5. `make_shared` + long-lived `weak_ptr` keeps memory around

With `make_shared`, the object and control block share one allocation. The object is destroyed when
the last `shared_ptr` goes, but the memory is freed only when the last `weak_ptr` goes too. For large
objects with long-lived weak references, `std::shared_ptr<T>(new T)` frees the object's memory sooner.

### 6. Passing `shared_ptr` by value costs atomics

Each copy does an atomic increment and decrement. If a function only uses the object, take `T&` or
`T*`. Take `shared_ptr` by value only when the function keeps a copy (and then `std::move` it in).

### 7. `use_count()` is not a synchronization tool

In multithreaded code the value can change right after you read it. Don't base logic on it.

## Bonus: the aliasing constructor

`std::shared_ptr<Engine>(car, &car->engine)` points at a member but shares ownership of the whole
`Car`, so the `Car` stays alive as long as the engine pointer does.
