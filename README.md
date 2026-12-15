# ring

A small header-only C++20 fixed-capacity ring buffer library.

```cmake
target_link_libraries(app PRIVATE ring::ring)
```

```cpp
#include <ring/buffer.hpp>
static_assert(ring::buffer<int, 4>::capacity() == 4);
```

Build and test: `cmake -S . -B build -G Ninja && cmake --build build && ctest --test-dir build`. See [docs](.trinity/docs/index.md).

## Public API

- `ring::buffer<T, N>`: a fixed-capacity ring buffer type with compile-time capacity `N`, which must be at least one. It holds FIFO elements in storage inside the object:
  - `capacity()` (static, returns `N`), `size()`, `empty()`, `full()`
  - `push(value)` and `emplace(args...)` return `false` and change nothing when the buffer is full
  - `push_overwrite(value)` evicts and returns the oldest element (a `std::optional<T>`) when full
  - `pop()`, `clear()`, `front()`, `back()` (the buffer must not be empty for `pop`, `front` and `back`)
  - `begin()`/`end()`/`cbegin()`/`cend()` iterate oldest to newest
  - copy and move construction and assignment; `T` needs a nothrow destructor
- `ring::ring`: the CMake INTERFACE target that exposes the `include/` directory and requires C++20.

## Development

Tests use Catch2 v3 and run through `ctest`. Formatting is checked with the `format-check` target, and clang-tidy runs during the build. Pass `-DRING_LLVM_ROOT=<llvm prefix>` to locate the LLVM tools.

CI builds and tests on every pull request with GCC 14 and Clang 18, and again with Clang 18 under ASan and UBSan.
