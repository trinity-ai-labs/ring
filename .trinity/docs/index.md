# ring

A header-only C++20 fixed-capacity ring buffer library (`ring::ring`, an INTERFACE CMake target).

## Rules for every change

- The version's single source is the `version` field of `trinity.json`; never add a second version literal.
- Tests are Catch2 v3 `*_test.cpp` files under `tests/`, listed in the `ring_tests` target.
- Code passes clang-tidy (during the build) and `format-check`.

## Commands

```
cmake -S . -B build -G Ninja && cmake --build build && ctest --test-dir build --output-on-failure
cmake --build build --target format-check
```

## Pages

- [Tests](rules/tests.md)
- [Build and tooling](tech-guide/toolchain/tooling.md)
