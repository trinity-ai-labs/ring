# Changelog

## 0.1.0 - 2026-12-15

### New

**ring::buffer, a fixed-capacity ring buffer for C++20.** `ring` is a header-only library that gives you `ring::buffer<T, N>`, a first-in-first-out queue whose capacity `N` is fixed at compile time. Elements are stored inside the buffer object itself, so it never allocates from the heap, and `T` does not need a default constructor. Move-only types such as `std::unique_ptr` work too. Every element is destroyed exactly once: when it is popped, overwritten or cleared, or when the buffer is destroyed.

**Full errors are explicit.** `push(value)` and `emplace(args...)` return `false` and leave the buffer unchanged when it is full. `push_overwrite(value)` evicts the oldest element and returns it to you as a `std::optional<T>`. The rest of the API covers `pop()`, `clear()`, `front()`, `back()`, `size()`, `empty()`, `full()` and a static `capacity()`. Forward iterators (`begin`/`end`/`cbegin`/`cend`) walk the elements from oldest to newest. Buffers support copy and move construction and assignment.

**Documented guarantees.** The README and header state exactly what each operation promises:

- **Pushing onto a buffer that is not full:** strong exception guarantee.
- **`push_overwrite` on a full buffer:** basic guarantee only.
- **Assignment:** clears the target first, so a throw leaves it empty.
- **`pop`, `front` and `back`:** need a non-empty buffer. This is asserted in debug builds and unchecked in release builds.
- **Iterators:** every change to the buffer invalidates all of them.
- **Threads:** the buffer is not thread-safe.

### Using it in your project

Link `ring::ring` through `add_subdirectory`, `FetchContent`, or `find_package(ring)` after `cmake --install`. You need a C++20 compiler and CMake 3.20 or newer. Install rules are generated only when ring is the top-level project. Pass `-DRING_INSTALL=ON` to force them when ring is a subproject, or `-DRING_INSTALL=OFF` to turn them off. The README walks through all three setups, and a runnable example in `example/main.cpp` shows the full, overwrite and move-only cases.

### Quality

The library is tested with GCC 14 and Clang 18. CI builds and tests every pull request on both compilers, plus a Clang 18 run under AddressSanitizer and UndefinedBehaviorSanitizer. The test suite checks element lifetimes, behaviour when an operation throws, and installing the library and then consuming it through `find_package`. ring is released under the MIT license.
