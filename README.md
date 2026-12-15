# ring

A small header-only C++20 fixed-capacity ring buffer library. It needs a C++20 compiler and CMake 3.20 or newer, and never allocates from the heap.

## Using ring

Each of these gives you the `ring::ring` target:

```cmake
# add_subdirectory
add_subdirectory(third_party/ring)
target_link_libraries(app PRIVATE ring::ring)
```

```cmake
# FetchContent
include(FetchContent)
FetchContent_Declare(ring
    GIT_REPOSITORY https://github.com/trinity-ai-labs/ring.git
    GIT_TAG <tag>)
FetchContent_MakeAvailable(ring)
target_link_libraries(app PRIVATE ring::ring)
```

```cmake
# find_package, after: cmake --install build --prefix <prefix>
find_package(ring REQUIRED)
target_link_libraries(app PRIVATE ring::ring)
```

Configure the consumer with `-DCMAKE_PREFIX_PATH=<prefix>` when the prefix is not a default location.

## Example

From [`example/main.cpp`](example/main.cpp), which runs as the `example` test:

```cpp
ring::buffer<int, 3> numbers;
numbers.push(1); // returns false, changing nothing, when full
const std::optional<int> evicted = numbers.push_overwrite(4); // evicts and returns the oldest when full
for (const int value : numbers) { // oldest to newest
    std::printf("%d\n", value);
}
```

## Public API

- `ring::buffer<T, N>`: a fixed-capacity ring buffer type with compile-time capacity `N`, which must be at least one. It holds FIFO elements in storage inside the object:
  - `capacity()` (static, returns `N`), `size()`, `empty()`, `full()`
  - `push(value)` and `emplace(args...)` return `false` and change nothing when the buffer is full
  - `push_overwrite(value)` evicts and returns the oldest element (a `std::optional<T>`) when full
  - `pop()`, `clear()`, `front()`, `back()` (the buffer must not be empty for `pop`, `front` and `back`)
  - `begin()`/`end()`/`cbegin()`/`cend()` iterate oldest to newest
  - copy and move construction and assignment; `T` needs a nothrow destructor
- `ring::ring`: the CMake INTERFACE target that exposes the `include/` directory and requires C++20.

## Guarantees

- `push` and `emplace` give the strong exception guarantee.
- `push_overwrite` on a full buffer gives only the basic guarantee, and only when constructing `T` can throw: the oldest element is already gone.
- `pop`, `front` and `back` require a non-empty buffer. This is asserted in debug builds and unchecked in release builds.
- `push`, `emplace`, `push_overwrite`, `pop`, `clear` and assignment invalidate every iterator.
- `ring::buffer` is not thread-safe: synchronise access yourself.
- Storage lives inside the object, so there is no heap allocation.

## Compilers and license

Tested with GCC 14 and Clang 18. ring is released under the MIT license; see [LICENSE](LICENSE).

## Development

Tests use Catch2 v3 and run through `ctest`. Formatting is checked with the `format-check` target, and clang-tidy runs during the build. Pass `-DRING_LLVM_ROOT=<llvm prefix>` to locate the LLVM tools.

CI builds and tests on every pull request with GCC 14 and Clang 18, and again with Clang 18 under ASan and UBSan.
